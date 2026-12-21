#!/usr/bin/env python
"""g10predict.py - the file-context tie (matching_rules G10) measured, predicted and solved (notes/vc6_g10.md).

MECHANISM (c2.dll, read + measured). Before colouring, c2 FUN_1072795a turns every immediate and every address
constant of a function into a constant pseudo-variable with a live range; ranges get ids 1, 2, 3.. in creation order.
The constant symbols sit in a 64-bucket hash (DAT_1079d750, FUN_10727f41): bucket = VALUE % 64 for an immediate and,
for an address constant (address of a string literal, function-local static, global, function, `$E` destructor
thunk), the symbol's FRONT-END SYMBOL NUMBER % 64 (symbol +0x28) = the c1xx counter that numbers every symbol of the
translation unit in declaration order. FUN_1072f55d then walks the buckets 0..63 (chain newest first) and frees the
range of every constant that is not worth a register onto a LIFO free list; the ranges of the function's VARIABLES
(and later split pieces) are created next and take those records WITH THEIR OLD IDS, last freed first
(FUN_10723758). The range id is the last tie key of the colouring list (equal priority, equal key -> higher id first)
and the order of bit-set walks over ranges, so an exact tie is decided by which freed constant's id each range
inherited = by the bucket ORDER of the function's freed constants. A declaration added or removed EARLIER in the
unit or its headers moves the number of every later symbol (+1 per declared name / member / parameter / enumerator,
+3 per inline accessor, +8 per class definition, ...): when that moves a freed address constant past another freed
constant's bucket, the ids the variables inherit change and an exact tie can flip.
Strings, statics and `$E` thunks of a function are numbered AT the function, so for most functions the whole effect
of the file context is ONE number: (symbol count before the function) mod 64.

SIGNATURE of a function = the ids of its freed constants in free order, cut to the last m (m = records actually
re-used). Equal signature => identical allocation (sound); the tables record which signatures give which code.

usage (needs one finished tools/cmp.sh; heavy modes take a `build` slot themselves):
  python tools/g10predict.py src/unit.cpp [--fn 0xADDR|NAME] [--all]   measure: constants, buckets, numbers, signature
  python tools/g10predict.py src/unit.cpp --fn 0xADDR --shift           model: signature classes for shifts 0..63
  python tools/g10predict.py --scan unit.cpp [unit.cpp ...]             compile shifts 0..63 (pad externs after the last
                                                                        #include); list the tie-sensitive functions,
                                                                        their code classes + scores; check the model
                                                                        (same signature -> same code); record them in
                                                                        tools/g10_tables.tsv
  python tools/g10predict.py --check [unit.cpp ...]                     recorded functions: measured signature ->
                                                                        predicted class/score vs the compiled code
  python tools/g10predict.py --solve [--top N]                          pads listed in tools/g10_pads.tsv: which can
                                                                        go while every recorded function keeps its
                                                                        best class; residual shift per unit
  python tools/g10predict.py --try "header.h=-3,other.h=+1" [units]     predict + compile: uniform symbol-count change
                                                                        at the top of headers (negative = remove)
  python tools/g10predict.py --weights                                  symbol-count weight of declaration forms
  python tools/g10predict.py --selftest                                 weights + model walk + header-pad predictions
"""
import argparse
import glob
import hashlib
import itertools
import os
import re
import shutil
import subprocess
import sys
import tempfile
import lr2paths
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import tiepredict as tp   # noqa: E402  (build_dbg, flags, fn_filter, words, dstr)

B_HASH = 0x10727f74     # FUN_10727f41: edx = bucket, [ebp-0x10] = constant operand node
B_NEW = 0x10728158      # after FUN_10723758: eax = the new constant's range, [ebp-4] = constant symbol
B_WALK = 0x1072f5ca     # FUN_1072f55d: esi = constant symbol in the bucket walk
B_POP = 0x107237ef      # FUN_10723758: a range record is taken from the free list (esi = record, +0x1c = old id)
TABLES = os.path.join(HERE, 'g10_tables.tsv')
PADS = os.path.join(HERE, 'g10_pads.tsv')
WORK = os.path.join(ROOT, 'build', 'g10predict')
PAD = 'extern int lr2_g10_pad_%d;'
ANN = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x([0-9a-fA-F]+)')


# ------------------------------------------------------------------ compile under the logger
def cl_flags():
    fl = [f for f in tp.flags() if f not in ('/Ox', '/Gf', '/O2')]
    return ['/O2'] + fl      # the build's /O2 (cmake/lr2_flags.cmake), also when a build dir overrides it (/Ox /Gf)


def compile_logged(cpp):
    """Compile cpp (headers: its own directory first, then src/) under the logger -> tmp dir (log.txt, u.asm, u.obj)."""
    cpp = os.path.abspath(cpp)
    dbg = tp.build_dbg()
    os.makedirs(WORK, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='g-', dir=WORK)
    node = '[ebp-0x10]'
    sym = '[%s+0x14]' % node
    sym3 = '[[%s+8]+0]' % sym
    open(os.path.join(tmp, 'bp.txt'), 'w').write(
        '%x [ecx+0x18]+0:24\n' % tp.FN_START +
        '%x %s+0:8 %s+0:12 [%s+0x18]+0:10 %s+0:12 [%s+0x18]+0:10\n' % (B_HASH, node, sym, sym, sym3, sym3) +
        '%x eax+0x1c:1\n' % B_NEW +
        '%x [esi+0x30]+0x14:1 [[esi+0x30]+0xc]+0x1c:1\n' % B_WALK +
        '%x esi+0x1c:1\n' % B_POP)
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, os.path.join(tmp, 'bp.txt'), os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + cl_flags() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), cpp]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    if not os.path.exists(log) or not os.path.exists(os.path.join(tmp, 'u.obj')):
        raise RuntimeError('compile failed: %s %s' % (r.stdout[-800:], r.stderr[-400:]))
    return tmp


def s32(x):
    return x - (1 << 32) if x & 0x80000000 else x


class Fn:
    def __init__(self, name):
        self.name = name
        self.consts = []     # dict(ord, kind, value, sym, num, bucket, rid)
        self.walk = []       # (rid, usecount) in bucket-walk order
        self.pops = []       # ids taken back from the free list after the walk
        self.asm = None      # md5 of the normalised listing
        self._last = None
        self._walked = False

    def freed(self):
        return [rid for rid, cnt in self.walk if s32(cnt) < 1]

    def tail(self):
        return max(1, min(len(self.pops), len(self.freed())))

    def signature(self):
        fr = self.freed()
        return tuple(fr[-self.tail():]) if fr else ()

    def model_freed(self, shift=None):
        """Predicted free order from the constants: buckets ascending, newest first inside a bucket.
        shift: callable(const) -> change of the symbol number (address constants only)."""
        fr = set(self.freed())
        rows = []
        for c in self.consts:
            b = c['bucket']
            if c['kind'] != 7 and c['num'] is not None and shift:
                b = (c['num'] + shift(c)) % 64
            rows.append((b, -c['ord'], c['rid']))
        rows.sort()
        return [r[2] for r in rows if r[2] in fr]

    def model_walk_ok(self):
        rows = sorted((c['bucket'], -c['ord'], c['rid']) for c in self.consts)
        return [r[2] for r in rows] == [r for r, _ in self.walk]

    def fingerprint(self):
        """The function's constants without their numbers (changes when the function's code changes)."""
        fr = set(self.freed())
        t = '|'.join('%d:%s:%d' % (c['kind'], re.sub(r'\$([A-Z])\d+', r'$\1', c['sym']), c['rid'] in fr)
                     for c in self.consts)
        return hashlib.md5(t.encode()).hexdigest()[:10]


def parse(log):
    fns = []
    cur = None
    for line in open(log, encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            cur = Fn(tp.dstr(ds[0]) if ds and ds[0] else '?')
            fns.append(cur)
        elif cur is None:
            continue
        elif addr == B_HASH:
            node = ds[0] if ds else []
            if len(node) < 7:
                continue
            kind = node[2] & 0xff
            regs = dict(x.split('=') for x in head[3:] if '=' in x)
            bucket = int(regs.get('edx', '0'), 16)
            if kind == 7:
                cur._last = dict(kind=7, value=node[6], sym='%d' % s32(node[6]), num=None, bucket=bucket)
            else:
                sy = ds[3] if kind == 3 else ds[1]
                nm = ds[4] if kind == 3 else ds[2]
                name = tp.dstr(nm) if nm else ''
                if not name or not all(31 < ord(ch) < 127 for ch in name):
                    name = '?'
                num = sy[10] if len(sy) > 10 else None
                if num is not None and num % 64 != bucket:
                    num = None
                cur._last = dict(kind=kind, value=None, sym=name, num=num, bucket=bucket)
        elif addr == B_NEW:
            c = dict(cur._last or dict(kind=0, value=None, sym='?', num=None, bucket=-1))
            c['rid'] = ds[0][0] if ds and ds[0] else -1
            c['ord'] = len(cur.consts)
            cur.consts.append(c)
        elif addr == B_WALK:
            if len(ds) > 1 and ds[0] and ds[1]:
                cur.walk.append((ds[1][0], ds[0][0]))
                cur._walked = True
        elif addr == B_POP:
            if cur._walked and ds and ds[0]:
                cur.pops.append(ds[0][0])
    return fns


def asm_hashes(asm):
    out = {}
    cur = None
    buf = []
    for l in open(asm, errors='replace'):
        l = l.rstrip('\n')
        if l.startswith('; File') or re.match(r'^; \d+ ', l) or l.startswith('; Line') or l.startswith('\tTITLE'):
            continue
        m = re.match(r'^(\S+)\s+PROC', l)
        if m:
            cur = m.group(1)
            buf = []
            continue
        if cur and re.match(r'^(\S+)\s+ENDP', l):
            out[cur] = hashlib.md5('\n'.join(buf).encode()).hexdigest()[:10]
            cur = None
            continue
        if cur:
            buf.append(re.sub(r'\$([A-Za-z]*)\d+', r'$\1N', l))
    return out


def measure(cpp, keep=False):
    """-> (list of Fn in compile order, tmp dir or None)."""
    tmp = compile_logged(cpp)
    fns = parse(os.path.join(tmp, 'log.txt'))
    ah = asm_hashes(os.path.join(tmp, 'u.asm'))
    for f in fns:
        f.asm = ah.get(f.name)
    if not keep:
        shutil.rmtree(tmp, ignore_errors=True)
        tmp = None
    return fns, tmp


# ------------------------------------------------------------------ source variants
def src_path(unit):
    return unit if os.path.isabs(unit) or os.path.exists(unit) else lr2paths.srcfile(unit)


def read(p):
    return open(p, errors='replace', newline='').read().replace('\r\n', '\n')


def pad_after_includes(text, pads):
    """after the last #include BEFORE the first annotated function (gtp1: renderstate.cpp has a second display.h
    include at its end; padding after that one put the pads behind every function)."""
    lines = text.split('\n')
    first = next((i for i, l in enumerate(lines) if re.match(r'//\s*(FUNCTION|STUB|TEMPLATE|LIBRARY):', l)),
                 len(lines))
    inc = [i for i, l in enumerate(lines[:first]) if re.match(r'\s*#\s*include', l)]
    at = (inc[-1] + 1) if inc else 0
    return '\n'.join(lines[:at] + pads + lines[at:])


def pad_header_top(text, pads):
    """after the include guard / pragma once (first #define or #pragma once line), else at the top."""
    lines = text.split('\n')
    for i, l in enumerate(lines[:40]):
        if re.match(r'\s*#\s*(define\s+\w+\s*$|pragma\s+once)', l):
            return '\n'.join(lines[:i + 1] + pads + lines[i + 1:])
    return '\n'.join(pads + lines)


def variant(unit, k=0, headers=None, tag='v', top=0):
    """Scratch copy of the unit with k pad externs after its last #include; headers = {name: new text} are written
    next to it together with a copy of every other src header (a header includes its siblings from its own
    directory first). Returns the scratch .cpp path (inside a fresh directory)."""
    os.makedirs(WORK, exist_ok=True)
    d = tempfile.mkdtemp(prefix='%s-' % tag, dir=WORK)
    text = read(src_path(unit))
    if k:
        text = pad_after_includes(text, [PAD % n for n in range(k)])
    if top:
        text = '\n'.join([PAD.replace('%d', 'top_%d') % n for n in range(top)]) + '\n' + text
    p = os.path.join(d, os.path.basename(unit))
    open(p, 'w', newline='').write(text)
    if headers:
        for h in lr2paths.src_files('.h') + lr2paths.src_files('.inl'):
            b = os.path.basename(h)
            q = os.path.join(d, lr2paths.include_name(h))      # the tree below src/, as the #include lines spell it
            os.makedirs(os.path.dirname(q), exist_ok=True)
            if b in headers:
                open(q, 'w', newline='').write(headers[b])
            else:
                shutil.copyfile(h, q)
    return p


def measure_variant(unit, k=0, headers=None, keep=False):
    p = variant(unit, k, headers)
    try:
        fns, tmp = measure(p, keep=keep)
    finally:
        if not keep:
            shutil.rmtree(os.path.dirname(p), ignore_errors=True)
    return fns, tmp


_SX = {}


def scorer():
    if 'h' not in _SX:
        import sx
        _SX['h'] = sx.Harness(ROOT, scorer=True, work=os.path.join(WORK, 'sx'))
    return _SX['h']


def unit_addrs(unit):
    """{decorated-name substring match -> address}: [(addr, name, cls)] from the unit's annotations."""
    p = src_path(unit)
    out = []
    for m in ANN.finditer(read(p)):
        try:
            nm, cls = tp.fn_filter(os.path.abspath(p), '0x' + m.group(1))
        except SystemExit:
            continue
        out.append((int(m.group(1), 16), nm, cls))
    return out


def addr_of(fname, addrs):
    hit = []
    for a, nm, cls in addrs:
        if cls and nm == cls:                      # constructor
            ok = fname.startswith('??0%s@' % cls)
        else:
            ok = fname.startswith('?%s@' % nm) and (not cls or fname.startswith('?%s@%s@' % (nm, cls)))
        if ok:
            hit.append(a)
    return hit[0] if len(hit) == 1 else None


# ------------------------------------------------------------------ tables
def load_tables():
    """{(unit, name): dict(addr, fp, pat, classes={letter: (score, asm)}, sigs=[(tuple ids, letter)])}"""
    out = {}
    if not os.path.exists(TABLES):
        return out
    for line in open(TABLES):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t')
        unit, addr, name, fp, pat, classes, sigs = f[:7]
        out[(unit, name)] = dict(
            addr=addr, fp=fp, pat=pat,
            classes={c.split(':')[0]: (float(c.split(':')[1]), c.split(':')[2]) for c in classes.split(' ')},
            sigs=[(tuple(int(x, 16) for x in s.split(':')[0].split(',') if x), s.split(':')[1]) for s in sigs.split(' ')])
    return out


def save_tables(tb):
    with open(TABLES, 'w', newline='\n') as o:
        o.write('# g10predict.py --scan: tie-sensitive functions (file-context tie, rule G10; notes/vc6_g10.md)\n'
                '# unit\taddr\tdecorated name\tconstant fingerprint\tcode class for 0..63 extra symbols after the includes | before everything'
                '\tclass:score:asm-hash\tfreed-id tail:class (signature table)\n')
        for (unit, name), r in sorted(tb.items()):
            o.write('\t'.join([unit, r['addr'], name, r['fp'], r['pat'],
                               ' '.join('%s:%.4f:%s' % (l, s, a) for l, (s, a) in sorted(r['classes'].items())),
                               ' '.join('%s:%s' % (','.join('%x' % x for x in t), l) for t, l in r['sigs'])]) + '\n')


def lookup(rec, freed):
    """freed = free order (ids) -> class letter or None."""
    for t, l in rec['sigs']:
        if len(freed) >= len(t) and tuple(freed[len(freed) - len(t):]) == t:
            return l
    return None


def best(rec):
    return max(s for s, _ in rec['classes'].values())


def scan(unit, record=True, jobs=4, quiet=False):
    """Two 64-step scans: pads after the last #include (moves only what the unit body declares: strings, statics, $E
    thunks) and pads before the first line (moves every symbol of the unit, as an edit early in a shared header does)."""
    unit = os.path.basename(unit)
    addrs = unit_addrs(unit)
    keys = [('inc', k) for k in range(64)] + [('top', k) for k in range(1, 64)]

    def run(key):
        pos, k = key
        p = variant(unit, k if pos == 'inc' else 0, top=k if pos == 'top' else 0, tag='s%s%d' % (pos, k))
        try:
            fns, tmp = measure(p, keep=True)
        except RuntimeError as e:
            return key, None, None, str(e)
        return key, fns, tmp, os.path.dirname(p)

    with ThreadPoolExecutor(jobs) as ex:
        rows = list(ex.map(run, keys))
    if rows[0][1] is None:
        sys.exit('%s does not compile in the harness: %s' % (unit, rows[0][3]))
    by = {}
    for key, fns, tmp, d in rows:
        for f in (fns or []):
            by.setdefault(f.name, {})[key] = f
    for n in by:
        by[n][('top', 0)] = by[n].get(('inc', 0))
    sens = [n for n, d in by.items() if len(set(f.asm for f in d.values() if f)) > 1 and len(d) == 128]
    scores = {}
    if sens:
        h = scorer()
        seen = {}
        for key, fns, tmp, d in rows:
            sk = tuple(by[n][key].asm for n in sens)
            if sk not in seen:
                seen[sk] = h.score_unit(h.src(unit), os.path.join(tmp, 'u.obj'))
            scores[key] = seen[sk]
        scores[('top', 0)] = scores[('inc', 0)]
    for key, fns, tmp, d in rows:
        if tmp:
            shutil.rmtree(tmp, ignore_errors=True)
        if d and os.path.isdir(d):
            shutil.rmtree(d, ignore_errors=True)
    tb = load_tables()
    for key in [x for x in tb if x[0] == unit]:
        del tb[key]
    out = []
    for n in sens:
        d = by[n]
        a = addr_of(n, addrs)
        letters = {}
        classes = {}
        sigs = {}
        ok = True
        pats = {}
        for pos in ('inc', 'top'):
            pat = ''
            for k in range(64):
                f = d[(pos, k)]
                l = letters.setdefault(f.asm, chr(ord('A') + len(letters)))
                pat += l
                if l not in classes:
                    classes[l] = (scores[(pos, k)].get(a, (-1.0,))[0] if a is not None else -1.0, f.asm)
                if sigs.setdefault(f.signature(), l) != l:
                    ok = False
            pats[pos] = pat
        fps = set(f.fingerprint() for f in d.values())
        walks = sum(1 for f in d.values() if f.model_walk_ok())
        # the model alone: the k = 0 constants, each number moved by k x (its measured change for one pad)
        pred = 0
        for pos in ('inc', 'top'):
            one = {c['ord']: c['num'] for c in d[(pos, 1)].consts}
            dl = {c['ord']: (one.get(c['ord']) - c['num']) if c['num'] is not None and one.get(c['ord']) is not None else 0
                  for c in d[('inc', 0)].consts}
            for k in range(64):
                f = d[(pos, k)]
                if tuple(d[('inc', 0)].model_freed(lambda c, k=k, dl=dl: k * dl[c['ord']])[-f.tail():]) == f.signature():
                    pred += 1
        rec = dict(addr=('0x%x' % a) if a is not None else '-', fp=d[('inc', 0)].fingerprint(),
                   pat=pats['inc'] + '|' + pats['top'], classes=classes,
                   sigs=sorted(((s, l) for s, l in sigs.items()), key=lambda x: (x[1], x[0])))
        tb[(unit, n)] = rec
        out.append((n, rec, ok, walks, pred, len(fps)))
        if not quiet:
            print('%s %s %s' % (unit, rec['addr'], n[:70]))
            print('   +0..63 symbols after the includes : %s' % pats['inc'])
            print('   +0..63 symbols before everything  : %s' % pats['top'])
            print('   classes: %s' % '  '.join('%s=%.2f%%' % (l, s * 100) for l, (s, _) in sorted(classes.items())))
            print('   model  : walk order = c2 in %d/128 compiles; signature from shifted constants right in %d/128; '
                  'signature -> code %s (%d signatures, %d code classes)%s'
                  % (walks, pred, 'consistent' if ok else 'INCONSISTENT', len(sigs),
                     len(classes), '' if len(fps) == 1 else '; constants differ between shifts (%d forms)' % len(fps)))
    if not sens and not quiet:
        print('%s: no tie-sensitive function (0..63 extra symbols at either place give identical code)' % unit)
    if record:
        save_tables(tb)
    return out


# ------------------------------------------------------------------ check / what-if
def check_unit(unit, tb, headers=None, k=0, quiet=False):
    """Measure the unit (optionally a variant) -> [(name, rec, predicted letter, actual letter, stale)]."""
    recs = {n: r for (u, n), r in tb.items() if u == unit}
    if not recs:
        return []
    fns, _ = measure_variant(unit, k=k, headers=headers)
    res = []
    for f in fns:
        r = recs.get(f.name)
        if not r:
            continue
        stale = f.fingerprint() != r['fp']
        pl = lookup(r, f.freed())
        al = [l for l, (s, a) in r['classes'].items() if a == f.asm]
        res.append((f.name, r, pl, al[0] if al else None, stale))
        if not quiet:
            b = best(r)

            def desc(l):
                return '?' if l is None else '%s=%.2f%%%s' % (l, r['classes'][l][0] * 100,
                                                             '' if r['classes'][l][0] >= b else ' (best %.2f%%)' % (b * 100))
            print('%-14s %-9s predicted %-22s compiled %-22s %s%s' % (
                unit, r['addr'], desc(pl) if pl else 'UNKNOWN signature', desc(al[0]) if al else 'NEW code (rescan)',
                'OK' if pl and al and pl == al[0] else ('MISPREDICTED' if pl and al else '-'),
                '  STALE table (function changed: rescan)' if stale else ''))
    return res


def cmd_check(units):
    tb = load_tables()
    units = [os.path.basename(u) for u in units] or sorted(set(u for u, _ in tb))
    bad = 0
    for u in units:
        for name, r, pl, al, stale in check_unit(u, tb):
            if not (pl and al and pl == al) or stale:
                bad += 1
    return bad


def load_pads():
    """tools/g10_pads.tsv: header<TAB>group<TAB>exact source line (stripped). -> {group: (header, [lines])}"""
    out = {}
    if os.path.exists(PADS):
        for line in open(PADS):
            if line.startswith('#') or not line.strip():
                continue
            h, g, text = line.rstrip('\n').split('\t', 2)
            out.setdefault(g, (h, []))[1].append(text.strip())
    return out


def remove_lines(text, lines):
    want = list(lines)
    out = []
    for l in text.split('\n'):
        if l.strip() in want:
            want.remove(l.strip())
            continue
        out.append(l)
    if want:
        raise KeyError('pad line not found: %s' % want[0])
    return '\n'.join(out)


def cmd_solve(top, verify=True):
    tb = load_tables()
    pads = load_pads()
    if not tb:
        sys.exit('need tools/g10_tables.tsv (--scan)')
    units = sorted(set(u for u, _ in tb))
    groups = sorted(pads)
    base = {}
    delta = {}      # (unit, group) -> {fn name: {const ord: per-pad change of the symbol number}}

    def job(args):
        u, g = args
        if g is None:
            return u, g, measure_variant(u)[0]
        h, lines = pads[g]
        return u, g, measure_variant(u, headers={h: remove_lines(read(lr2paths.srcfile(h)), lines)})[0]

    jobs = [(u, None) for u in units] + [(u, g) for u in units for g in groups]
    with ThreadPoolExecutor(4) as ex:
        for u, g, fns in ex.map(job, jobs):
            d = {f.name: f for f in fns if (u, f.name) in tb}
            if g is None:
                base[u] = d
            else:
                delta[(u, g)] = d
    # per-pad deltas
    per = {}
    for (u, g), d in delta.items():
        n = len(pads[g][1])
        for name, f in d.items():
            b = base[u].get(name)
            if b is None or len(b.consts) != len(f.consts):
                per[(u, g, name)] = None       # the pad changes the function itself: cannot model
                continue
            dd = {}
            for c0, c1 in zip(b.consts, f.consts):
                if c0['num'] is not None and c1['num'] is not None:
                    dd[c0['ord']] = (c1['num'] - c0['num']) / float(n)
            per[(u, g, name)] = dd
    print('pads: ' + ', '.join('%s (%s) x%d' % (g, pads[g][0], len(pads[g][1])) for g in groups))
    print('symbol-number change per removed pad, per unit (function-local constants):')
    for u in units:
        row = []
        for g in groups:
            vals = set()
            for name in base[u]:
                dd = per.get((u, g, name))
                if dd:
                    vals.add(min(dd.values()))
            row.append('%s %s' % (g, '/'.join('%g' % v for v in sorted(vals)) if vals else '0'))
        print('  %-18s %s' % (u, '  '.join(row)))

    def status(x, extra=0):
        """x = {group: removed count}, extra = symbols added before everything.
        -> (hard_ok, soft, unknown, rows): hard_ok = every function whose best class is 100% is predicted at 100%;
        soft = sum over the other functions of (predicted score - current score); unknown = signatures not in the
        tables (not counted as ok)."""
        hard = True
        soft = 0.0
        unk = 0
        rows = []
        for u in units:
            for name, f in base[u].items():
                r = tb[(u, name)]

                def sh(c, u=u, name=name):
                    t = extra
                    for g, n in x.items():
                        dd = per.get((u, g, name))
                        if dd and n:
                            t += dd.get(c['ord'], 0) * n
                    return int(round(t))
                l = lookup(r, f.model_freed(sh))
                cur = lookup(r, f.freed())
                curs = r['classes'][cur][0] if cur else -1
                is_hard = best(r) >= 1.0 - 1e-9
                if l is None:
                    unk += 1
                    if is_hard:
                        hard = False
                elif is_hard:
                    if r['classes'][l][0] < 1.0 - 1e-9:
                        hard = False
                else:
                    soft += r['classes'][l][0] - curs
                rows.append((u, name, l))
        return hard, soft, unk, rows

    def rowtext(rows):
        return ' '.join('%s:%s' % (tb[(u, n)]['addr'][2:], l or '?') for u, n, l in rows)

    total = sum(len(base[u]) for u in units)
    nhard = sum(1 for u in units for n in base[u] if best(tb[(u, n)]) >= 1.0 - 1e-9)
    combos = []
    for x in itertools.product(*[range(len(pads[g][1]) + 1) for g in groups]):
        xd = dict(zip(groups, x))
        hard, soft, unk, rows = status(xd)
        combos.append((hard, sum(x), soft, xd, unk, rows))
    combos.sort(key=lambda c: (c[0], c[1], c[2]), reverse=True)
    allpads = sum(len(pads[g][1]) for g in groups)
    print('\n%d functions in the tables (%d reach 100%% = hard constraints; the others count as a score sum); '
          '%d removal combinations, %d keep every 100%% function' % (total, nhard, len(combos), sum(1 for c in combos if c[0])))
    for c in combos[:top]:
        print('  remove %2d/%d  %s  %s  others %+.2f%%  unknown %d   [%s]' % (
            c[1], allpads, ' '.join('%s=%d' % (g, c[3][g]) for g in groups), 'KEEPS-100' if c[0] else 'drops a 100% function',
            c[2] * 100, c[4], rowtext(c[5])))
    full = dict((g, len(pads[g][1])) for g in groups)
    print('\nall %d pads removed + r symbols added before everything (r names at the top of the first header every '
          'unit includes); r that keep every 100%% function:' % allpads)
    good = []
    for r in range(64):
        hard, soft, unk, rows = status(full, r)
        if hard:
            good.append(r)
            print('  r=%-2d others %+.2f%%  [%s]' % (r, soft * 100, rowtext(rows)))
    if not good:
        print('  none')
    return combos, good


def cmd_try(spec, units):
    """spec 'header.h=-3,other.h=+2,group=2' -> header.h=N: N pad externs at the top of the header (negative counts
    are emulated by padding 64-N: the counter only matters mod 64); group=N: the first N pads of that group of
    tools/g10_pads.tsv removed ('all' = every one). Predicts, compiles and compares each recorded function."""
    tb = load_tables()
    pads = load_pads()
    units = [os.path.basename(u) for u in units] or sorted(set(u for u, _ in tb))
    heads = {}

    def text(h):
        return heads[h] if h in heads else read(lr2paths.srcfile(h))
    parts = [p.split('=') for p in spec.split(',') if p]
    for key, n in parts:
        if key in pads:
            h, lines = pads[key]
            heads[h] = remove_lines(text(h), lines if n == 'all' else lines[:int(n)])
    for key, n in parts:
        if key not in pads:
            heads[key] = pad_header_top(text(key), [PAD.replace('%d', key.split('.')[0] + '_%d') % i
                                                    for i in range(int(n) % 64)])
    bad = 0
    for u in units:
        for name, r, pl, al, stale in check_unit(u, tb, headers=heads):
            if not (pl and al and pl == al):
                bad += 1
    return bad


# ------------------------------------------------------------------ weights / selftest
PROBE_TAIL = '''
int g_sink;
void Use(int*);
void Name(const char*, int);
int Probe(int a)
{
	static int s_probe;
	Use(&s_probe);
	Use(&s_probe);
	g_sink = a;
	Use(&g_sink);
	Name("probe", 70);
	Name("second", 135);
	return a + 772;
}
'''
FORMS = [
    ('extern int x;', 'extern int x;', 1),
    ('int x;  /  static int x;  /  const int k = 5;', 'int x;', 1),
    ('typedef int T;', 'typedef int T;', 1),
    ('struct Fwd;', 'struct Fwd;', 1),
    ('struct E {};', 'struct E {};', 8),
    ('struct E { int a; };', 'struct E { int a; };', 9),
    ('struct E { int a; int b; int c; };', 'struct E { int a; int b; int c; };', 11),
    ('struct E { int a : 1; int b : 2; };', 'struct E { int a : 1; int b : 2; };', 10),
    ('enum En { A, B, C };', 'enum En { A, B, C };', 4),
    ('int f();', 'int f();', 1),
    ('int f(int a, int b);', 'int f(int a, int b);', 3),
    ('int f(int a) { return a; }', 'int f(int a) { return a; }', 3),
    ('int f(int a) { int b = a; return b; }', 'int f(int a) { int b = a; return b; }', 4),
    ('const char* f() { return "abc"; }', 'const char* f() { return "abc"; }', 3),
    ('struct E { void F(); };', 'struct E { void F(); };', 9),
    ('struct E { int F(int a); };', 'struct E { int F(int a); };', 10),
    ('struct E { int a; int F() { return a; } };   (inline accessor = 3)', 'struct E { int a; int F() { return a; } };', 12),
    ('struct E { int a; void S(int v) { a = v; } }; (inline setter = 4)', 'struct E { int a; void S(int v) { a = v; } };', 13),
    ('struct E { E(); };   (declared ctor replaces the implicit one)', 'struct E { E(); };', 8),
    ('struct E { E() {} };', 'struct E { E() {} };', 10),
    ('struct E { virtual void F(); };', 'struct E { virtual void F(); };', 12),
    ('struct E { static int s; };', 'struct E { static int s; };', 10),
    ('#define X 1', '#define X 1', 0),
]


def probe_num(prefix):
    os.makedirs(WORK, exist_ok=True)
    d = tempfile.mkdtemp(prefix='w-', dir=WORK)
    p = os.path.join(d, 'probe.cpp')
    open(p, 'w').write(prefix + '\n' + PROBE_TAIL)
    try:
        fns, _ = measure(p)
    finally:
        shutil.rmtree(d, ignore_errors=True)
    for f in fns:
        for c in f.consts:
            if 's_probe' in c['sym']:
                return c['num'], f
    return None, None


def cmd_weights(forms=FORMS, quiet=False):
    base, _ = probe_num('')
    bad = 0
    with ThreadPoolExecutor(4) as ex:
        nums = list(ex.map(lambda fm: probe_num(fm[1])[0], forms))
    for (label, pre, exp), n in zip(forms, nums):
        w = n - base if n is not None else None
        if w != exp:
            bad += 1
        if not quiet:
            print('%+4s  %s%s' % (w, label, '' if w == exp else '   (expected %+d)' % exp))
    return bad


def cmd_selftest():
    fails = 0
    # 1. the counter: weights of declaration forms
    sub = [FORMS[0], FORMS[4], FORMS[5], FORMS[10], FORMS[16], FORMS[22]]
    bad = cmd_weights(sub, quiet=True)
    print('weights   : %d/%d declaration forms advance the symbol number as documented' % (len(sub) - bad, len(sub)))
    fails += bad
    # 2. the probe function's constants: bucket = value % 64 / symbol number % 64, model walk = c2's walk
    num, f = probe_num('')
    ok = f is not None and f.model_walk_ok() and all(
        (c['kind'] == 7 and c['bucket'] == c['value'] % 64) or (c['kind'] != 7 and c['num'] is not None and
                                                                 c['bucket'] == c['num'] % 64) for c in f.consts)
    print('buckets   : %s (probe: %d constants)' % ('OK' if ok else 'FAIL', len(f.consts) if f else 0))
    fails += 0 if ok else 1
    # 3. real units: recorded functions, header-level pads (NOT the scan's insertion point): predicted vs compiled
    tb = load_tables()
    if not tb:
        print('real      : SKIP (no tools/g10_tables.tsv)')
    else:
        units = sorted(set(u for u, _ in tb))[:3]
        tot = good = unk = 0
        for u in units:
            for n in (0, 5, 17, 40):
                heads = {'stubs.h': pad_header_top(read(lr2paths.srcfile('stubs.h')),
                                                   [PAD.replace('%d', 'st_%d') % i for i in range(n)])} if n else None
                for name, r, pl, al, stale in check_unit(u, tb, headers=heads, quiet=True):
                    tot += 1
                    if pl is None:
                        unk += 1
                    elif al is not None and pl == al:
                        good += 1
        print('real      : %d/%d predictions = compiled code (%d unknown signatures) on %s with 0/5/17/40 symbols '
              'added at the top of stubs.h' % (good, tot, unk, ', '.join(units)))
        fails += tot - good - unk
    print('selftest %s' % ('PASS' if not fails else 'FAIL (%d)' % fails))
    return fails


# ------------------------------------------------------------------ plain measurement
def show(f, verbose=True):
    fr = set(f.freed())
    print('== %s: %d constants, %d freed, %d records re-used' % (f.name, len(f.consts), len(fr), len(f.pops)))
    if verbose:
        for c in f.consts:
            print('  #%-3d id=%-3x bucket=%-2d %s %s%s' % (c['ord'], c['rid'], c['bucket'],
                                                        'imm ' if c['kind'] == 7 else 'adr%d' % c['kind'], c['sym'],
                                                        ('  num=%d' % c['num']) if c['num'] is not None else '') +
                  ('   FREED' if c['rid'] in fr else ''))
        print('  walk      : ' + ' '.join('%x%s' % (r, '*' if r in fr else '') for r, _ in f.walk))
        print('  model walk: %s' % ('same' if f.model_walk_ok() else 'DIFFERENT'))
        print('  re-used   : ' + ' '.join('%x' % r for r in f.pops))
    print('  signature : ' + ' '.join('%x' % r for r in f.signature()))


def in_slot():
    """heavy modes: re-run under a `build` slot (tools/slots.sh) unless already inside one."""
    if os.environ.get('G10_INSLOT') or os.environ.get('LR2_NOSLOT'):
        return
    sl = os.path.join(HERE, 'slots.sh')
    if not os.path.exists(sl):
        return
    env = dict(os.environ)
    env['G10_INSLOT'] = '1'
    sys.exit(subprocess.call(['bash', sl, 'run', 'build', '8', '--weight', '4', '--', sys.executable] + sys.argv, env=env))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('units', nargs='*')
    ap.add_argument('--fn')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--shift', action='store_true')
    ap.add_argument('--scan', action='store_true')
    ap.add_argument('--no-record', action='store_true')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--solve', action='store_true')
    ap.add_argument('--top', type=int, default=12)
    ap.add_argument('--try', dest='try_', metavar='SPEC')
    ap.add_argument('--weights', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.scan or a.solve or a.selftest or a.check or a.try_:
        in_slot()
    if a.selftest:
        sys.exit(1 if cmd_selftest() else 0)
    if a.weights:
        sys.exit(1 if cmd_weights() else 0)
    if a.scan:
        for u in a.units:
            scan(u, record=not a.no_record)
        return
    if a.check:
        sys.exit(1 if cmd_check(a.units) else 0)
    if a.solve:
        cmd_solve(a.top)
        return
    if a.try_:
        sys.exit(1 if cmd_try(a.try_, a.units) else 0)
    if not a.units:
        ap.error('unit.cpp required')
    unit = src_path(a.units[0])
    fns, _ = measure(unit)
    sel = fns
    if a.fn:
        filt = tp.fn_filter(os.path.abspath(unit), a.fn)
        sel = [f for f in fns if tp.fn_match(filt, f.name)]
    for f in sel:
        if a.fn or a.all or len(f.freed()) > 1:
            show(f, verbose=bool(a.fn) or a.all)
        if a.shift:
            seen = {}
            s = ''
            for k in range(64):
                sig = tuple(f.model_freed(lambda c, k=k: k)[-f.tail():])
                s += seen.setdefault(sig, chr(ord('A') + len(seen)))
            print('  model, 0..63 extra symbols before the function: ' + s)


if __name__ == '__main__':
    main()
