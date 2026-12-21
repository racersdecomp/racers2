"""s10system.py (g10r3) - the SECOND header-count system: the unit-wide `$S<n>` counter (rule D35, g10r2
STATIC-MEMBER-SCOUNTER). Called as `python tools/g10solve.py --system ...` together with the G10 table, or directly.

WHY. Every in-class static DATA member declaration a unit sees (const or not, in-class initialised too) advances the
unit's `$S<n>` / `$E<n>` counter by one (no symbol is emitted for it). A function-local static's init guard is named
`?$S<n>@...`; its decorated name is the key of the .bss walk (rule D10: bucket = hash(key) & 0x3ff, ascending), so
the counter decides where every guard sits in the unit's .bss and with it which neighbour an end-of-array / guard
address names. Functions that reference those addresses change score (g10r2: 0x439bd0, 0x4409a0, 0x467de0,
0x4e0db0, 0x4fcba0, 0x46b4d0, 0x43a1b0 initialiser). Moving a file-scope global into a class (a real PS2 class
static) is +1 per declaration in EVERY unit that sees the class: the lever of this system, and its hazard.

MODEL (exact on our probes, checked by --selftest): the .bss of a unit = (a) the hashed walk over the symbols without
an initialiser, ascending bucket, same bucket = later declared first, then (b) `= 0` variables in declaration order.
A counter shift s renames every guard `$S<n>` -> `$S<n+s>`; nothing else in (a) changes. So the layout at any shift
is PREDICTED from one object file (no compile); a layout CLASS = the resulting order (tools/s10_scan.tsv).
SCORES come from FULL BUILDS only (--observe, tools/s10_obs.tsv): fscore CANNOT score a counter shift (g10r3,
measured: it links the variant's .bss offsets but names addresses through the base build's map / static pairing,
so a moved guard reads as its old neighbour: aisupervisor 0x44a920 92.81 under fscore at S=+4, 100 in the full
build at S=+4). A class no build has shown prints '?': measure it with tools/cmp.sh, then --observe.

  python tools/s10system.py --scan [UNIT ...]   layout classes over S = lo..+47 per unit with guards (model)
  python tools/s10system.py --observe build/reccmp.json [--spec "h=+s,..."] [--tag T]
                                                record a full build's scores per layout class (spec = that build's
                                                static-member edits relative to THIS tree; empty = this tree).
                                                Columns: unit, layout, addr, score, tag, form (no name: derived).
  python tools/s10system.py --table             per S-unit: functions whose score depends on S, current class, the S
                                                windows of each class, ALLOWED S (every 100% function keeps)
  python tools/s10system.py --plan "objectlist.h=+9,aisupervisor.h=+4"   S shift per unit (static DATA members
                                                added per header) -> predicted layout class + score per function
  python tools/s10system.py --selftest          model vs compiler (layouts at several s) + tools/s10_regress.tsv
  python tools/s10system.py --count HEADER ...  in-class static data member declarations in a header (what --plan
                                                needs; check it with --diff after the edit)
  python tools/s10system.py --diff [BASE]       measured per S-unit: guard shift vs BASE (default integration)
In g10solve: `--plan "h=+d/+s"` = d G10 symbols and s static data members on header h (both systems at once).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import lr2paths
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, 'src')
SCAN = os.path.join(HERE, 's10_scan.tsv')
REGRESS = os.path.join(HERE, 's10_regress.tsv')
SPAD = os.path.join(HERE, 's10_spad.tsv')
sys.path.insert(0, HERE)
import staticorder as so  # noqa: E402

HI = 47                       # scan S = lo..HI (lo = -(invisible numbers before the first guard), clamped to -24)
GUARD = re.compile(r'^\?\$S(\d+)@')
LETTERS = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'


def is_guard(key):
    return bool(GUARD.match(key))


def bss_items(obj):
    """[(offset, key)] of the unit's .bss symbols in address order (locals, guards, class statics: decorated key;
    plain globals: identifier) - the D10 key of each."""
    syms = so.obj_symbols(obj, globals_too=True)
    seen, out = set(), []
    for sec, off, key, name, fn in sorted(syms, key=lambda t: t[1]):
        if sec != '.bss' or key in seen:
            continue
        seen.add(key)
        out.append((off, key))
    return out


def split_walk(items):
    """(walk, tail): the walk is the longest prefix in non-decreasing bucket order; the tail = `= 0` variables."""
    n = 0
    last = -1
    for i, (_, k) in enumerate(items):
        b = so.bucket(k)
        if b < last:
            break
        last = b
        n = i + 1
    return [k for _, k in items[:n]], [k for _, k in items[n:]]


def shifted(key, s):
    m = GUARD.match(key)
    return '?$S%d@' % (int(m.group(1)) + s) + key[m.end():] if m and s else key


def predict(items, s):
    """-> (order: tuple of the CURRENT keys in predicted .bss order, ambiguous: bool). Same bucket: the current
    relative order is kept (later declared first); a guard moved into an occupied bucket is ambiguous (its
    declaration order against the other symbol is not in the object)."""
    walk, tail = split_walk(items)
    rows = []
    amb = False
    for i, k in enumerate(walk):
        rows.append((so.bucket(shifted(k, s)), i, k))
    rows.sort()
    for a, b in zip(rows, rows[1:]):
        if a[0] == b[0] and s and (is_guard(a[2]) or is_guard(b[2])):
            amb = True
    return tuple(k for _, _, k in rows) + tuple(tail), amb


def guards(items):
    return sorted(int(GUARD.match(k).group(1)) for _, k in items if is_guard(k))


def fingerprint(items):
    """keys with guard numbers made relative to the first guard (a counter shift keeps it; any other change of the
    unit's statics changes it)."""
    import hashlib
    g = guards(items)
    g0 = g[0] if g else 0
    ks = sorted(shifted(k, -g0) for _, k in items)
    return hashlib.md5('\n'.join(ks).encode()).hexdigest()[:10]


def lower_bound(obj):
    """legal S below 0: the invisible counter numbers before the first guard (staticorder counter)."""
    syms = so.counter_symbols(obj)
    if not syms:
        return 0
    first = min((n for n, v in syms.items() if v[0] == 'S' and v[2]), default=None)
    if first is None:
        return 0
    hidden = [n for n in range(1, first) if n not in syms]
    return -min(len(hidden), 24)


# ---------------------------------------------------------------------------------------------- compiling
def spad(s, tag='u'):
    """s in-class static DATA member declarations (one pad struct): +s on the $S counter."""
    if s <= 0:
        return []
    return ['struct lr2_s10_pad_%s { %s };' % (tag, ' '.join('static int a%d;' % i for i in range(s)))]


def g10pads(n, tag='u'):
    import g10predict as g
    return [g.PAD.replace('%d', 's10%s_%%d' % tag) % i for i in range(n % 64)]


def load_spad():
    w = {}
    if os.path.exists(SPAD):
        for ln in open(SPAD):
            if ln.strip() and not ln.startswith('#'):
                k, v = ln.split()[:2]
                w[int(k)] = int(v)
    return w


def spad_weight(s):
    """G10 front-end symbols the pad struct of s statics consumes (calibrated by --calibrate: w = a + b*s)."""
    if s <= 0:
        return 0
    w = load_spad()
    if s in w:
        return w[s]
    if 1 in w and 2 in w:
        return w[1] + (w[2] - w[1]) * (s - 1)
    sys.exit('no G10 weight for the static pad: run `python tools/s10system.py --calibrate` first')


def neutral_pads(s, tag='u'):
    """s statics + G10 pads so the G10 count is unchanged mod 64 (S moves alone)."""
    return spad(s, tag) + g10pads(-spad_weight(s), tag)


def compile_obj(unit, top=(), headers=None):
    """plain compile of the unit (scratch copy, `top` lines first) -> (tmpdir, obj path). headers = {name: text}."""
    import g10predict as g
    import tempfile
    p = g.variant(unit, 0, headers, tag='s')
    d = os.path.dirname(p)
    if top:
        text = g.read(p)
        open(p, 'w', newline='').write('\n'.join(top) + '\n' + text)
    tp = g.tp
    env = dict(os.environ)
    env['INCLUDE'] = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98', 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    obj = os.path.join(d, 'u.obj')
    cmd = [os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + g.cl_flags() + ['/Fo' + obj, os.path.abspath(p)]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=d, timeout=900)
    if not os.path.exists(obj):
        shutil.rmtree(d, ignore_errors=True)
        raise RuntimeError('compile failed: %s' % ' '.join(r.stdout.split())[-300:])
    return d, obj


def unit_items(unit, top=(), headers=None):
    d, obj = compile_obj(unit, top, headers)
    try:
        return bss_items(obj), lower_bound(obj)
    finally:
        shutil.rmtree(d, ignore_errors=True)


def build_obj(unit):
    p = lr2paths.objfile(os.path.join(ROOT, 'build'), unit)
    return p if os.path.exists(p) else None


def calibrate():
    """measure the G10 symbols consumed by the static pad struct (s = 1, 2, 3, 8) on gameflow.cpp."""
    import g10predict as g
    unit = 'gameflow.cpp'

    def nums(s):
        p = g.variant(unit, 0, None, tag='c')
        text = g.read(p)
        open(p, 'w', newline='').write('\n'.join(spad(s, 'cal')) + '\n' + text)
        try:
            fns, _ = g.measure(p)
        finally:
            shutil.rmtree(os.path.dirname(p), ignore_errors=True)
        return {(f.name, c['sym']): c['num'] for f in fns for c in f.consts if c.get('num') is not None}
    base = nums(0)
    out = ['# s10system --calibrate: G10 symbols consumed by `struct P { static int a0; ... };` (s statics)']
    for s in (1, 2, 3, 8):
        n = nums(s)
        ds = sorted(set(n[k] - base[k] for k in base if k in n))
        print('s=%d: symbol shift(s) %s' % (s, ds))
        out.append('%d\t%d' % (s, ds[0] if len(ds) == 1 else max(ds)))
    open(SPAD, 'w', newline='\n').write('\n'.join(out) + '\n')
    return 0


# ---------------------------------------------------------------------------------------------- classes / scan
def norm_order(order, g0):
    """a layout as text independent of the absolute counter: guard numbers relative to g0 (the first guard now)."""
    import hashlib
    return hashlib.md5('\n'.join(shifted(k, -g0) for k in order).encode()).hexdigest()[:10]


def classes_of(items, lo, hi=HI):
    """-> (string over s = lo..hi of class letters, {letter: (norm hash, representative s >= 0 or None)})"""
    g0 = (guards(items) or [0])[0]
    sig, s_str = {}, []
    order = list(range(0, hi + 1)) + list(range(-1, lo - 1, -1))
    lab = {}
    for s in order:
        o, amb = predict(items, s)
        h = norm_order(o, g0 + 0) if True else None
        if h not in sig:
            sig[h] = (LETTERS[len(sig)] if len(sig) < len(LETTERS) else '~', s if s >= 0 else None)
        lab[s] = sig[h][0]
    for s in range(lo, hi + 1):
        s_str.append(lab[s])
    return ''.join(s_str), {v[0]: (h, v[1]) for h, v in sig.items()}


OBS = os.path.join(HERE, 's10_obs.tsv')


def guard_units():
    import glob
    out = []
    for o in sorted(glob.glob(os.path.join(ROOT, 'build', 'CMakeFiles', 'lr2.dir', 'src', '**', '*.cpp.obj'), recursive=True)):
        if any(is_guard(k) for _, k in bss_items(o)):
            out.append(lr2paths.unit_of_obj(o))
    return out


def origin():
    import g10budget as gb
    return gb.scan_origin_tag()


# obs-form check (sco29): an observation says what ONE source form of a function scores at a layout; after a rewrite
# an old row advertises an S window that no longer exists (0x4a9880). Column 7 = hash of the function's source text.
MARK = re.compile(r'^\s*//\s*(FUNCTION|STUB|SYNTHETIC|TEMPLATE|LIBRARY|GLOBAL|VTABLE|STRING):\s*LEGORACERS2\s+'
                  r'(0x[0-9a-fA-F]+)')


def source_forms(text):
    """{addr: hash of its `// FUNCTION:` block, comments and white space removed} for one source file's text.
    Header / inline changes elsewhere are NOT seen."""
    import hashlib
    lines = text.split('\n')
    marks = [(i, m) for i, ln in enumerate(lines) for m in [MARK.match(ln)] if m]
    out = {}
    for n, (i, m) in enumerate(marks):
        if m.group(1) not in ('FUNCTION', 'STUB'):
            continue
        j = i + 1
        while j < len(lines) and not MARK.match(lines[j]):
            j += 1
        body = re.sub(r'//[^\n]*|/\*.*?\*/', ' ', '\n'.join(lines[i:j]), flags=re.S)
        out['0x%x' % int(m.group(2), 16)] = hashlib.md5(''.join(body.split()).encode()).hexdigest()[:8]
    return out


def tree_forms(units):
    out = {}
    for u in units:
        p = lr2paths.srcfile(u)
        out[u] = source_forms(open(p, encoding='utf-8', errors='replace').read()) if os.path.exists(p) else {}
    return out


def obs_rows():
    """[[unit, layout, addr, score, tag, form]] of the file, one row per (unit, layout, addr) (the newest), form
    '-' = unknown. The name is not stored: it is derived from the address (unit_names)."""
    rows = []
    if os.path.exists(OBS):
        for ln in open(OBS):
            if ln.startswith('#') or not ln.strip():
                continue
            t = ln.rstrip('\n').split('\t')
            rows.append((t + ['-'])[:6])
    last = {}
    for i, r in enumerate(rows):
        last[(r[0], r[1], r[2])] = i
    return [r for i, r in enumerate(rows) if last[(r[0], r[1], r[2])] == i]


_NAME_CACHE = {}


def unit_names(unit):
    """{addr: 'Class::member' or 'member'} from the unit's source annotations (the dropped s10_obs.tsv name column)."""
    if unit not in _NAME_CACHE:
        import g10predict as g
        _NAME_CACHE[unit] = {'0x%x' % a: (cls + '::' + nm if cls else nm) for a, nm, cls in g.unit_addrs(unit)}
    return _NAME_CACHE[unit]


def stale_obs(rows, forms=None):
    """indices of rows made on an OLDER source form that claim a HIGHER score than any observation of the current
    form (a false S window). Older rows that are not higher stay: they still warn that a counter shift costs."""
    forms = forms or tree_forms({r[0] for r in rows})
    best = {}
    for u, h, ad, v, tag, form in rows:
        if form == forms[u].get(ad):
            best[(u, ad)] = max(best.get((u, ad), -1.0), float(v))
    return [i for i, (u, h, ad, v, tag, form) in enumerate(rows)
            if (u, ad) in best and form != forms[u].get(ad) and float(v) > best[(u, ad)]]


def load_obs():
    """{(unit, layout hash): {addr: (score, name, tag)}} from full builds (--observe), stale-form rows left out."""
    out = {}
    rows = obs_rows()
    drop = set(stale_obs(rows))
    for i, (u, h, ad, v, tag, _) in enumerate(rows):
        if i not in drop:
            out.setdefault((u, h), {})[ad] = (float(v), unit_names(u).get(ad, ad), tag)
    return out


def load_scan():
    """{unit: {'lo', 'fp', 'g0', 'origin', 's': str, 'cls': {letter: (hash, None)}, 'fns': {addr: {'name', 'score':
    {letter: score}}}}}; fns = the unit's functions whose FULL-BUILD score differs between observed layout classes."""
    out = {}
    if not os.path.exists(SCAN):
        return out
    for ln in open(SCAN):
        if ln.startswith('#') or not ln.strip():
            continue
        t = ln.rstrip('\n').split('\t')
        if t[0] == 'U':
            _, u, lo, fp, g0, org, s, cls = t[:8]
            out[u] = dict(lo=int(lo), fp=fp, g0=int(g0), origin=org, s=s, fns={},
                          cls={c.split(':')[0]: (c.split(':')[1], None) for c in cls.split(',') if c})
    obs = load_obs()
    for u, r in out.items():
        h2c = {h: c for c, (h, _) in r['cls'].items()}
        per = {}
        for (uu, h), fns in obs.items():
            if uu != u or h not in h2c:
                continue
            for ad, (v, name, tag) in fns.items():
                per.setdefault(ad, [name, {}])[1][h2c[h]] = v
        for ad, (name, sc) in per.items():
            if len(set(sc.values())) > 1:
                r['fns'][ad] = dict(name=name, score=sc)
    return out


def cmd_scan(units, jobs):
    """layout classes per unit with guards (model only: exact, no scoring; scores come from --observe)."""
    units = units or guard_units()
    old = load_scan()
    org = origin()
    cur = current(units, jobs)
    for u in units:
        if isinstance(cur[u], str):
            print('scan %s: COMPILE FAILED %s' % (u, cur[u]))
            continue
        items, lo = cur[u]
        if not guards(items):
            old.pop(u, None)
            continue
        s_str, cls = classes_of(items, lo)
        old[u] = dict(lo=lo, fp=fingerprint(items), g0=guards(items)[0], origin=org, s=s_str, cls=cls, fns={})
        print('scanned %-24s lo=%d first guard $S%d, %d layout classes over S = %d..%d' % (
            u, lo, guards(items)[0], len(cls), lo, HI))
    save_scan(old)
    return 0


def save_scan(sc):
    out = ['# s10system --scan: per unit with $S guards the .bss layout class at each counter shift S = lo..%d (model, '
           'rule D10/D35; exact vs the compiler, --selftest). Scores: tools/s10_obs.tsv (--observe, full builds).' % HI,
           '# U unit lo fingerprint first-guard origin classes(S=lo..) letter:layouthash,...']
    for u in sorted(sc):
        r = sc[u]
        out.append('\t'.join(['U', u, str(r['lo']), r['fp'], str(r['g0']), r['origin'], r['s'],
                              ','.join('%s:%s' % (c, h) for c, (h, _) in sorted(r['cls'].items()))]))
    open(SCAN, 'w', newline='\n').write('\n'.join(out) + '\n')


def cmd_observe(json_path, spec, tag, jobs=6):
    """record a FULL build's scores (reccmp.json) per S-unit layout class. spec {header: s} = the S shift of the
    built tree relative to the CURRENT working tree (empty: the build is of this tree). G10-table functions are
    left out (their changes are G10, not S)."""
    import json
    import g10predict as g
    sys.path.insert(0, HERE)
    import g10system as gs
    sc = load_scan()
    closure = gs.headers_seen()
    data = {e['address']: e for e in json.load(open(json_path))['data']}
    g10 = set(ad for (u, ad) in gs.load_scan())
    units = sorted(sc)
    cur = current(units, jobs)
    rows = []
    for u in units:
        if isinstance(cur[u], str):
            continue
        items, _ = cur[u]
        s = sum(v for h, v in spec.items() if h in (closure(u) | {u}))
        o, amb = predict(items, s)
        h = norm_order(o, (guards(items) or [0])[0])
        for a, _, _ in g.unit_addrs(u):
            ad = '0x%x' % a
            e = data.get(ad)
            if e is None or ad in g10:
                continue
            v = 100.0 * e.get('matching', 0) - (0.001 if e.get('effective') else 0)
            rows.append([u, h, ad, '%.3f' % v, tag])
    forms = tree_forms(units)
    rows = [r + [forms[r[0]].get(r[2], '-')] for r in rows]
    head = ['# s10system --observe: full-build score per (unit, layout hash, function). 99.999 = effective-only 100.',
            '# form = hash of the function source at observation (obs-form check: an older form may not claim more).',
            '# name is not stored: derive it from the address (s10system.unit_names). One row per (unit, layout, addr).',
            '# unit\tlayout\taddr\tscore\ttag\tform']
    keys = set(tuple(r[:3]) for r in rows)
    keep = [r for r in obs_rows() if tuple(r[:3]) not in keys] + rows
    drop = set(stale_obs(keep))
    keep = [r for i, r in enumerate(keep) if i not in drop]
    open(OBS, 'w', newline='\n').write('\n'.join(head + ['\t'.join(r) for r in keep]) + '\n')
    print('observed %d function rows in %d S-units (%s); purged %d stale-form rows' % (
        len(rows), len(units), tag, len(drop)))
    return 0


# ---------------------------------------------------------------------------------------------- the current tree
def current(units, jobs=6, headers=None):
    """{unit: (items, lo) or error string} from a fresh plain compile of the working tree (headers: overrides)."""
    def one(u):
        try:
            return u, unit_items(u, (), headers)
        except Exception as e:  # noqa: BLE001
            return u, ' '.join(str(e).split())[:200]
    with ThreadPoolExecutor(jobs) as ex:
        return dict(ex.map(one, units))


def class_at(row, items, s):
    """(letter or None, ambiguous) of the unit's layout at counter shift s from the CURRENT items."""
    o, amb = predict(items, s)
    h = norm_order(o, (guards(items) or [0])[0])
    for c, (hh, _) in row['cls'].items():
        if hh == h:
            return c, amb
    return None, amb


def fmt(v):
    return '%.2f' % v if v is not None else '?'


def runs(ok, lo):
    out, i, n = [], 0, len(ok)
    while i < n:
        if ok[i]:
            j = i
            while j + 1 < n and ok[j + 1]:
                j += 1
            out.append('%+d' % (i + lo) if i == j else '%+d..%+d' % (i + lo, j + lo))
            i = j + 1
        else:
            i += 1
    return ','.join(out) or 'none'


def unit_view(row, items, lo):
    """per S in lo..HI: (letter, amb); and ALLOWED[] (every function at 100 now keeps 100; unknown = not allowed)."""
    cl = [class_at(row, items, s) for s in range(lo, HI + 1)]
    now = class_at(row, items, 0)[0]
    keep = []
    for c, amb in cl:
        ok = c is not None
        for f in row['fns'].values():
            v0 = f['score'].get(now) if now else None
            if v0 is not None and v0 >= 100 and (c is None or f['score'].get(c, 0) < 100):
                ok = False
        keep.append(ok)
    return cl, now, keep


def cmd_table(jobs=6, units=None):
    sc = load_scan()
    if not sc:
        print('no S scan: run `python tools/s10system.py --scan` (or g10solve --system --sscan)')
        return 0
    units = [u for u in sorted(sc) if sc[u]['fns'] and (not units or u in units)]
    cur = current(units, jobs)
    print('\nS SYSTEM ($S counter, rule D35 / g10r2): %d units whose function scores depend on the counter (scan: %s).'
          ' S = in-class static DATA members ADDED that the unit sees.' % (len(units), os.path.relpath(SCAN, ROOT)))
    for u in units:
        row = sc[u]
        if isinstance(cur[u], str):
            print('\n%s: COMPILE FAILED %s' % (u, cur[u]))
            continue
        items, lo = cur[u]
        g0 = guards(items)[0] if guards(items) else 0
        cl, now, keep = unit_view(row, items, lo)
        st = 'OK' if fingerprint(items) == row['fp'] else 'STALE (statics changed since the scan: rescan)'
        print('\n%s  first guard $S%d (scan $S%d, p=%+d) %s; legal S >= %d' % (u, g0, row['g0'], g0 - row['g0'], st, lo))
        for ad, f in sorted(row['fns'].items()):
            v0 = f['score'].get(now) if now else None
            best = sorted(set(f['score'].values()), reverse=True)
            wins = []
            for v in best[:3]:
                wins.append('%s at S = %s' % (fmt(v), runs([c is not None and f['score'].get(c) == v
                                                            for c, _ in cl], lo)))
            print('  %-9s %-40s now %-7s | %s' % (ad, f['name'][:40], fmt(v0), '; '.join(wins)))
        print('  ALLOWED (every 100%% function keeps): S = %s' % runs(keep, lo))
    return 0


def plan_rows(spec, closure, jobs=6, live=False, quiet=False, every=False):
    """spec {header or unit .cpp: s}. -> [(unit, addr, name, S, now score, after score or None, note)]"""
    sc = load_scan()
    sh = {}
    for u in sc:
        seen = closure(u) | {u}
        sh[u] = sum(v for h, v in spec.items() if h in seen)
    units = [u for u in sorted(sc) if sc[u]['fns'] and (sh[u] or every)]
    cur = current(units, jobs)
    out = []
    for u in units:
        row = sc[u]
        if isinstance(cur[u], str):
            out.append((u, '-', 'COMPILE FAILED', sh[u], None, None, cur[u]))
            continue
        items, lo = cur[u]
        now = class_at(row, items, 0)[0]
        aft, amb = class_at(row, items, sh[u])
        note = ''
        if sh[u] < lo:
            note = 'below the legal bound %d' % lo
        if aft is None:
            note = (note + ' ' if note else '') + 'new layout (not scanned)%s' % (' AMBIGUOUS tie' if amb else '')
        elif amb:
            note = 'ambiguous same-bucket tie'
        for ad, f in sorted(row['fns'].items()):
            out.append((u, ad, f['name'], sh[u], f['score'].get(now) if now else None,
                        f['score'].get(aft) if aft else None, note))
    return out


def print_plan(rows):
    print('\nS SYSTEM (static data members): unit, function, S, score now -> after')
    bad = 0
    for u, ad, name, s, v0, v1, note in rows:
        flag = ''
        if v0 is not None and v1 is not None and v1 != v0:
            flag = 'DROP' if v1 < v0 else 'GAIN'
        elif v1 is None:
            flag = 'UNKNOWN'
        bad += (v0 or 0) >= 100 and (v1 is None or v1 < 100)
        print('  %-24s %-9s S=%+-4d %-7s -> %-7s %-7s %s %s' % (u, ad, s, fmt(v0), fmt(v1), flag, name[:36], note))
    if not rows:
        print('  no S-dependent function sees the edited headers')
    print('  %d S-dependent function(s) at 100%% would drop (or are unknown)' % bad)
    return bad


# ---------------------------------------------------------------------------------------------- count / diff / selftest
def count_statics(text):
    """in-class static DATA member declarations in a header text (functions, file-scope statics excluded)."""
    text = re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', text, flags=re.S))
    n, depth, stack = 0, 0, []
    tok = re.finditer(r'(\b(?:class|struct|union)\s+\w+[^;{]*\{)|(\{)|(\})|(\bstatic\b[^;{}]*;)', text)
    for m in tok:
        if m.group(1):
            stack.append(True)
        elif m.group(2):
            stack.append(False)
        elif m.group(3):
            if stack:
                stack.pop()
        elif m.group(4) and stack and stack[-1]:
            decl = m.group(4)
            if '(' not in decl.split('=')[0]:
                n += decl.split('=')[0].count(',') + 1
    return n


def cmd_count(headers):
    for h in headers:
        p = h if os.path.exists(h) else lr2paths.srcfile(h)
        print('%-28s %d in-class static data member declaration(s)' % (os.path.basename(p), count_statics(
            open(p, errors='replace').read())))
    return 0


def cmd_diff(base, jobs=6):
    import g10hdr as gh
    hdrs = gh.changed_headers(base)
    sc = load_scan()
    units = [u for u in sorted(sc) if sc[u]['fns']]
    bt = {}
    for h in hdrs:
        t = subprocess.run(['git', 'show', '%s:src/%s' % (base, h)], cwd=ROOT, capture_output=True, text=True,
                           errors='replace')
        bt[h] = t.stdout.replace('\r\n', '\n') if t.returncode == 0 else ''
    print('\nS SYSTEM diff vs %s (headers: %s)' % (base, ' '.join(hdrs) or 'none'))
    for h in hdrs:
        cur = open(lr2paths.srcfile(h), errors='replace').read() if os.path.exists(lr2paths.srcfile(h)) else ''
        d = count_statics(cur) - count_statics(bt[h])
        if d:
            print('  %-24s static data members %+d (counted)' % (h, d))
    now = current(units, jobs)
    was = current(units, jobs, bt) if hdrs else now
    bad = 0
    for u in units:
        if isinstance(now[u], str) or isinstance(was[u], str):
            print('  %-24s COMPILE FAILED' % u)
            continue
        (i1, _), (i0, _) = now[u], was[u]
        s = (guards(i1) or [0])[0] - (guards(i0) or [0])[0]
        c0, c1 = class_at(sc[u], i0, 0)[0], class_at(sc[u], i1, 0)[0]
        for ad, f in sorted(sc[u]['fns'].items()):
            v0 = f['score'].get(c0) if c0 else None
            v1 = f['score'].get(c1) if c1 else None
            if s or v0 != v1:
                bad += (v0 or 0) >= 100 and (v1 is None or v1 < 100)
                print('  %-24s %-9s S=%+d  %s -> %s  %s' % (u, ad, s, fmt(v0), fmt(v1), f['name'][:40]))
    return 1 if bad else 0


SAMPLE = ['bonusvortex.cpp', 'legocar.cpp', 'tornado.cpp', 'renderstate.cpp', 'mobilebody.cpp', 'controller.cpp',
          'lightning.cpp', 'joystick.cpp']


def selftest(jobs=6):
    """1. model vs compiler: the layout predicted from the s = 0 object equals the compiled one at s = 1, 4, 9, 13
    (neutral pads) for the sample units.  2. tools/s10_regress.tsv: measured full-build transitions."""
    bad = tot = 0
    jobsl = [(u, s) for u in SAMPLE for s in (0, 1, 4, 9, 13)]

    def one(a):
        u, s = a
        try:
            return a, unit_items(u, neutral_pads(s, 't'))[0]
        except Exception as e:  # noqa: BLE001
            return a, str(e)
    with ThreadPoolExecutor(jobs) as ex:
        got = dict(ex.map(one, jobsl))
    for u in SAMPLE:
        base = got[(u, 0)]
        if isinstance(base, str):
            print('selftest %s: compile failed %s' % (u, base))
            bad += 1
            continue
        base = [(o, k) for o, k in base if not k.startswith('?a')]
        for s in (1, 4, 9, 13):
            act = got[(u, s)]
            if isinstance(act, str):
                bad += 1
                continue
            act = [k for _, k in act if 'lr2_s10_pad' not in k]
            pred, amb = predict(base, s)
            pred = [shifted(k, s) for k in pred]
            tot += 1
            if pred != act:
                bad += 1
                i = next((i for i, (x, y) in enumerate(zip(pred, act)) if x != y), min(len(pred), len(act)))
                print('selftest MISS %s s=%d%s: first difference at %d: predicted %s, compiled %s' % (
                    u, s, ' (ambiguous tie)' if amb else '', i, pred[i] if i < len(pred) else '-',
                    act[i] if i < len(act) else '-'))
    print('model vs compiler: %d/%d layouts right' % (tot - bad, tot))
    rb = regress()
    return 1 if bad or rb else 0


def regress():
    """rows: plan<TAB>unit<TAB>addr<TAB>measured score after<TAB>source. The plan is evaluated on the CURRENT tree
    (the rows are re-measured on a full build of the same tree when added)."""
    if not os.path.exists(REGRESS):
        print('no %s' % os.path.relpath(REGRESS, ROOT))
        return 0
    sys.path.insert(0, HERE)
    import g10system as gs
    closure = gs.headers_seen()
    rows = [ln.rstrip('\n').split('\t') for ln in open(REGRESS) if ln.strip() and not ln.startswith('#')]
    plans = {}
    for r in rows:
        plans.setdefault(r[0], []).append(r)
    ok = n = 0
    for plan, rs in plans.items():
        spec = {}
        for part in plan.split(','):
            h, _, v = part.partition('=')
            spec[h.strip()] = int(v)
        pr = {(u, ad): v1 for u, ad, _, _, _, v1, _ in plan_rows(spec, closure, every=True)}
        for r in rs:
            n += 1
            want = float(r[3])
            got = pr.get((r[1], r[2]))
            hit = got is not None and abs(got - want) < 0.01 or (got is None and want < 0)
            ok += hit
            if not hit:
                print('regress MISS %s %s %s: predicted %s, measured %s (%s)' % (plan, r[1], r[2], fmt(got), r[3], r[4]))
    print('regression rows: %d/%d right' % (ok, n))
    return n - ok


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('units', nargs='*')
    ap.add_argument('--scan', action='store_true')
    ap.add_argument('--table', action='store_true')
    ap.add_argument('--plan')
    ap.add_argument('--diff', nargs='?', const='integration')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--calibrate', action='store_true')
    ap.add_argument('--count', action='store_true')
    ap.add_argument('--observe', metavar='RECCMP_JSON')
    ap.add_argument('--spec', default='', help='with --observe: S shift of that build vs this tree, "h=+s,..."')
    ap.add_argument('--tag', default='')
    ap.add_argument('--jobs', type=int, default=6)
    a = ap.parse_args(argv)
    if a.count:
        return cmd_count(a.units)
    import g10predict as g
    g.in_slot()
    if a.calibrate:
        return calibrate()
    if a.scan:
        return cmd_scan(a.units, a.jobs)
    if a.observe:
        spec = {}
        for part in filter(None, a.spec.split(',')):
            h, _, v = part.partition('=')
            spec[h.strip()] = int(v.split('/')[-1])
        return cmd_observe(a.observe, spec, a.tag or os.path.basename(a.observe), a.jobs)
    if a.selftest:
        return selftest(a.jobs)
    if a.diff:
        return cmd_diff(a.diff, a.jobs)
    if a.plan:
        import g10system as gs
        spec = {}
        for part in a.plan.split(','):
            h, _, v = part.partition('=')
            spec[h.strip()] = int(v.split('/')[-1])
        return 1 if print_plan(plan_rows(spec, gs.headers_seen(), a.jobs)) else 0
    return cmd_table(a.jobs, a.units)


if __name__ == '__main__':
    sys.exit(main())
