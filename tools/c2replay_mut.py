#!/usr/bin/env python
"""c2replay_mut.py - single deterministic edits of a saved set of intermediate files, then c2 alone (tools/c2replay.py
mutate). The front end is not run again, so each edit changes ONE input of the back end that no source edit can
change alone.

  python tools/c2replay.py mutate DIR --fn 0xADDR --kind K [--n N] [--at I] [--which W] [--keep]
  python tools/c2replay.py mutate DIR --fn 0xADDR --kind all|K1,K2 --sweep   (op194) every single edit of those kinds
             (every local x flag bit / class value / neighbour pair, every key shift 1..63, pads 1..11), one scorer,
             one line each + BEST. 28 tail rows x ~430 edits: 0 real gains (notes/workers/op194.md)

Controls (the object must stay identical):
  null       no edit: the files go through the decoder and the editor and come back byte-equal
  move       the function's blocks are copied to the end of ex and sy and its record repointed
  shift      seven unread bytes are inserted before the function's blocks (every later offset moves)
Edits:
  keyshift   the keys of the address constants the function refers to become fresh keys = old + N (mod 64).
             --which own (default): the symbols numbered while the function body was parsed (its strings, statics,
             guards, atexit thunks); all: every non-local symbol it refers to. N = 64 is a control (rule G10).
  localkeys  the keys of the function's own parameters, locals and labels become fresh keys = old + N (mod 64)
  pad        N unused local records (copies of the last local, fresh keys) are added to the function's sy block
  gpad       N unused unit-level variable records (fresh keys) are added to gl before the function's record
  reorder    two neighbouring local records of the sy block change places (--at I = which pair), keys unchanged
  swapstmt   two neighbouring simple statements (the tokens between two line marks) change places (--at I)
  flag       bit N of the flags word of local --at I is flipped
  class      the storage class byte of local --at I is set to N
  unname     the name of local --at I is removed (a named local becomes an unnamed temporary)
  name       unnamed local --at I gets a name
  lines      every line number of the function is increased by N
  insert     copies of existing IL tokens (indices as `dump` numbers them, --which "i,j,k" in that order) are
             spliced in after token --at: hand-built statements, e.g. `x = x` or a duplicate `if (x == 0) goto L`
             (op172: dead and redundant uses built this way never reach the register allocator's counts)

The result line gives: return code of c2, whether the function's code bytes or relocations differ from the saved
reference object, the score against the original before -> after, and how many OTHER functions of the unit changed.
"""
import os
import re
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2replay_il as IL  # noqa: E402


class Full:
    """a saved set with every function body decoded"""

    def __init__(self, d):
        self.u = u = IL.Unit(d)
        self.bodies = {}            # ex offset -> (tokens, reader)
        self.syms = {}              # sy offset -> (records, reader)
        for f in u.funcs:
            if f.f['ex'] not in self.bodies:
                self.bodies[f.f['ex']] = IL.read_body(u.data['ex'], f.f['ex'], u.tb)
            if f.f['sy'] not in self.syms:
                self.syms[f.f['sy']] = IL.read_syms(u.data['sy'], f.f['sy'])
        self.maxkey = max(v for _, _, _, v in self.keys())
        self.hdr_count = u.glr.prims[3]         # [kind D, offset, value] = number of keys in the unit
        self.fresh = max(self.maxkey + 1, self.hdr_count[2])
        self.edits = []                         # (file, off, end, bytes, before)
        self.repoint = {}                       # id(function record) -> (ex position, sy position) old coordinates

    def keys(self):
        """every symbol key in gl, sy and ex: (file, offset, byte length, value)"""
        u = self.u
        for kind, off, v in u.glr.prims:
            if kind == 'K' and off not in u.glr.notkey:
                yield 'gl', off, len(IL.enc('K', v)), v
        for _, r in self.syms.values():
            for kind, off, v in r.prims:
                if kind == 'K' and off not in r.notkey:
                    yield 'sy', off, len(IL.enc('K', v)), v
        for _, r in self.bodies.values():
            for kind, off, v in r.prims:
                if kind == 'K':
                    yield 'ex', off, len(IL.enc('K', v)), v

    def new_key(self, like=None, add=0):
        k = self.fresh
        if like is not None:
            while k % 64 != (like + add) % 64:
                k += 1
        self.fresh = k + 1
        return k

    def remap(self, m):
        """m = {old key: new key}, everywhere. Returns {old key: occurrences in the undecoded files}."""
        for s, off, n, v in self.keys():
            if v in m:
                self.edits.append((s, off, off + n, IL.enc('K', m[v]), False))
        other = {}
        for s in self.u.data:
            if s in ('gl', 'sy', 'ex'):
                continue
            b = self.u.data[s]
            for old, new in m.items():
                pat = IL.enc('K', old)
                if len(pat) < 4:
                    raise IL.FormatError('key %d is a 2 byte key: cannot be found safely in il%s' % (old, s))
                p = b.find(pat)
                while p >= 0:
                    self.edits.append((s, p, p + 4, IL.enc('K', new), False))
                    other[old] = other.get(old, 0) + 1
                    p = b.find(pat, p + 4)
        return other

    def files(self):
        """apply the edits -> {suffix: bytes}"""
        u = self.u
        per = {}
        for e in self.edits:
            per.setdefault(e[0], []).append(e)

        def moved(s, off):
            return off + sum(len(nb) - (end - o) for _, o, end, nb, before in per.get(s, ())
                             if o < off or (o == off and before))
        gl = list(per.get('gl', ()))
        if self.fresh > self.hdr_count[2]:
            o = self.hdr_count[1]
            gl.append(('gl', o, o + 4, struct.pack('<I', self.fresh), False))
        for f in u.funcs:
            ex, sy = self.repoint.get(id(f), (f.f['ex'], f.f['sy']))
            nex, nsy = moved('ex', ex), moved('sy', sy)
            if nex == f.f['ex'] and nsy == f.f['sy']:
                continue
            for i, v in ((f.f['ex_prim'], nex), (f.f['sy_prim'], nsy)):
                o = f.prims[i][1]
                end = f.prims[i + 1][1] if i + 1 < len(f.prims) else f.end
                gl.append(('gl', o, end, IL.enc('V', v), False))
        per['gl'] = gl
        out = {}
        for s, es in per.items():
            b = u.data[s]
            es = sorted(es, key=lambda e: (e[1], not e[4]))
            parts, p = [], 0
            for _, o, end, nb, _b in es:
                if o < p:
                    raise IL.FormatError('overlapping edits in il%s at %#x' % (s, o))
                parts.append(b[p:o])
                parts.append(nb)
                p = end
            parts.append(b[p:])
            nb = b''.join(parts)
            if nb != b:
                out[s] = nb
        return out


def span(prims, i, end):
    """byte range of primitive i of a record or token"""
    return prims[i][1], (prims[i + 1][1] if i + 1 < len(prims) else end)


def rec_with(rec, data, repl):
    """the bytes of a record with some primitives replaced: repl = {primitive index: bytes}"""
    out, p = [], rec.off
    for i in sorted(repl):
        o, e = span(rec.prims, i, rec.end)
        out += [data[p:o], repl[i]]
        p = e
    out.append(data[p:rec.end])
    return b''.join(out)


def local_vars(syms):
    return [r for r in syms if r.kind in (1, 2)]


KEY_I, NAME_I = 2, 4        # primitive index of key and name in a variable record (kinds 1, 2)


def flags_i(rec):
    ks = [i for i, p in enumerate(rec.prims) if p[0] == 'K']
    return ks[1]


def class_i(rec):
    # kind level key b1 name type(1 or 2 bytes) b2 class
    n = 5
    while rec.prims[n][0] == 'B' and rec.prims[n][1] < rec.prims[5][1] + (2 if rec.prims[5][2] & 0x80 else 1):
        n += 1
    return n + 1


def mutate(d, fn, kind, n=0, at=0, which='own'):
    """-> (Full, description, files)"""
    F = Full(d)
    u = F.u
    f = u.find(fn)
    toks, exr = F.bodies[f.f['ex']]
    syms, syr = F.syms[f.f['sy']]
    ex, sy, gl = u.data['ex'], u.data['sy'], u.data['gl']
    own = set()
    for r in syms:
        for k in ('key', 'key2'):
            if k in r.f:
                own.add(r.f[k])
    lv = local_vars(syms)
    desc = kind
    if kind == 'null':
        pass
    elif kind == 'move':
        F.edits.append(('ex', len(ex), len(ex), ex[f.f['ex']:exr.p], False))
        F.edits.append(('sy', len(sy), len(sy), sy[f.f['sy']:syr.p], False))
        F.repoint[id(f)] = (len(ex), len(sy))
    elif kind == 'shift':
        F.edits.append(('ex', f.f['ex'], f.f['ex'], b'\xee' * 7, True))
        F.edits.append(('sy', f.f['sy'], f.f['sy'], b'\xee' * 7, True))
    elif kind in ('keyshift', 'localkeys'):
        if kind == 'localkeys':
            sel = sorted(k for k in own if k in set(r.f['key'] for r in syms if 'key' in r.f))
        else:
            lo = min(r.f['key'] for r in lv) if lv else f.f['key']
            ref = set(p[2] for t in toks for p in t.keys()) - set(r.f['key'] for r in syms if r.kind in (1, 2, 3))
            ref.discard(f.f['key'])
            sel = sorted(k for k in ref if k in u.names and (which == 'all' or k >= lo))
            if which == 'all':
                sel = [k for k in sel if k >= 0x8000]      # a 2-byte key cannot be moved (see Full.remap)
            if which.startswith('k'):
                sel = [int(x) for x in which[1:].split(',')]
        m = {k: F.new_key(k, n) for k in sel}
        other = F.remap(m)
        desc = '%s %+d: %d keys (%s)%s' % (kind, n, len(m), ' '.join('%d>%d' % kv for kv in sorted(m.items())[:8]),
                                           ', %d occurrences patched in the undecoded files' % sum(other.values())
                                           if other else '')
    elif kind == 'pad':
        src = lv[-1]
        b = b''.join(rec_with(src, sy, {KEY_I: IL.enc('K', F.new_key()), NAME_I: IL.enc('Z', 'c2pad%d' % i)})
                     for i in range(n))
        F.edits.append(('sy', src.end, src.end, b, False))
        desc = 'pad: %d unused locals after %s' % (n, src.f['name'])
    elif kind == 'gpad':
        src = [r for r in u.gl if r.kind == 1 and r.f['flags'] & 0x200 == 0][at]
        b = b''.join(rec_with(src, gl, {KEY_I: IL.enc('K', F.new_key()), NAME_I: IL.enc('Z', '?c2pad%d@@3HA' % i)})
                     for i in range(n))
        F.edits.append(('gl', f.off, f.off, b, False))
        desc = 'gpad: %d copies of the record of %s before the function record' % (n, src.f['name'])
    elif kind == 'reorder':
        pairs = [(a, b) for a, b in zip(syms, syms[1:]) if a.kind in (1, 2) and b.kind in (1, 2)
                 and a.f['level'] == b.f['level'] and a.f['class'] == b.f['class']]
        a, b = pairs[at]
        F.edits.append(('sy', a.off, b.end, b.raw(sy) + a.raw(sy), False))
        desc = 'reorder: records of %s and %s swapped (%d pairs available)' % (a.f['name'], b.f['name'], len(pairs))
    elif kind == 'swapstmt':
        labels = set(r.f['key'] for r in syms if r.kind == 3)
        segs, cur = [], None
        for t in toks:
            if t.op == 0x4f and t.sub == 1:
                if cur and all(x.op == 0x4f and x.sub == 1 and x.prims[1][2] == t.prims[1][2] for x in cur):
                    cur.append(t)           # (op201) the front end writes each line mark twice: one statement head
                    continue
                if cur and len(cur) > 1:
                    segs.append(cur)
                cur = [t]
            elif cur is not None:
                simple = t.op not in (0x53, 0x54, 0x4d, 0x4f) and not any(p[2] in labels for p in t.keys())
                if simple:
                    cur.append(t)
                else:
                    if len(cur) > 1:
                        segs.append(cur + [None])       # ends at a non-simple token: not swappable
                    cur = None
        pairs = [(a, b) for a, b in zip(segs, segs[1:]) if a[-1] is not None and b[-1] is not None
                 and a[-1].end == b[0].off and a[-1].op == 0x4b and b[-1].op == 0x4b]
        a, b = pairs[at]
        F.edits.append(('ex', a[0].off, b[-1].end, ex[b[0].off:b[-1].end] + ex[a[0].off:a[-1].end], False))
        desc = 'swapstmt: statements at lines %d and %d swapped (%d pairs available)' % (
            a[0].prims[1][2], b[0].prims[1][2], len(pairs))
    elif kind in ('flag', 'class', 'unname', 'name'):
        r = lv[at]
        if kind == 'flag':
            i = flags_i(r)
            F.edits.append(('sy',) + span(r.prims, i, r.end) + (IL.enc('K', r.f['flags'] ^ (1 << n)), False))
            desc = 'flag: local %s flags %04x -> %04x' % (r.f['name'], r.f['flags'], r.f['flags'] ^ (1 << n))
        elif kind == 'class':
            i = class_i(r)
            assert r.prims[i][2] == r.f['class'], (r.prims, i)
            F.edits.append(('sy',) + span(r.prims, i, r.end) + (bytes([n]), False))
            desc = 'class: local %s storage class %d -> %d' % (r.f['name'], r.f['class'], n)
        else:
            new = '' if kind == 'unname' else 'c2named'
            F.edits.append(('sy',) + span(r.prims, NAME_I, r.end) + (IL.enc('Z', new), False))
            desc = '%s: local "%s" -> "%s"' % (kind, r.f['name'], new)
    elif kind == 'lines':
        for t in toks:
            if t.op == 0x4f and t.sub == 1:
                o, e = span(t.prims, 1, t.end)
                F.edits.append(('ex', o, e, IL.enc('S', t.prims[1][2] + n), False))
        desc = 'lines: every line number %+d' % n
    elif kind == 'insert':
        # copies of existing IL tokens (dump numbering, --which i,j,k in order) spliced in after token --at
        idx = [int(x) for x in which.split(',')]
        blob = b''.join(ex[toks[i].off:toks[i].end] for i in idx)
        F.edits.append(('ex', toks[at].end, toks[at].end, blob, False))
        desc = 'insert: tokens %s after token %d' % (which, at)
    else:
        raise SystemExit('unknown kind %s' % kind)
    return F, f, desc, F.files()


LBL = re.compile(r'^\$L\d+$')


def fn_sig(o, name):
    r = o.function(name)
    if r is None:
        return None
    body, relocs, _ = r
    # $Lnnnnn (jump table / switch labels) are named from a running number: the name is not code
    return body, tuple((va, t, LBL.sub('$L', s.name) if s else None) for va, t, s in relocs)


def judge(u, f, obj, C, addr=None, score=None):
    """compare an object with the saved reference -> dict"""
    from permuter import coff
    ref = coff.Obj(os.path.join(u.dir, 'ref.obj'))
    new = coff.Obj(obj)
    name = f.f['name']
    a, b = fn_sig(ref, name), fn_sig(new, name)
    others = 0
    for g in u.funcs:
        if g is not f and g.f['name'] in ref.by_name:
            if fn_sig(ref, g.f['name']) != fn_sig(new, g.f['name']):
                others += 1
    out = {'changed': a != b, 'others': others, 'len': (len(a[0]) if a else None, len(b[0]) if b else None),
           'same_obj': C.same_obj(os.path.join(u.dir, 'ref.obj'), obj)}
    if addr is not None and score is not None:
        out['before'] = score.score(addr, u.meta['unit'], os.path.join(u.dir, 'ref.obj'))
        out['after'] = score.score(addr, u.meta['unit'], obj)
    return out


def run_mut(C, d, fn, kind, n=0, at=0, which='own', score=None, keep=False, tag=None):
    """-> dict(rc, desc, changed, others, before, after, same_obj)"""
    try:
        F, f, desc, files = mutate(d, fn, kind, n, at, which)
    except (IndexError, IL.FormatError) as e:
        return {'rc': None, 'desc': '%s: not applicable (%s)' % (kind, e)}
    u = F.u
    tag = tag or 'mut-%s-%d-%d' % (kind, n, at)
    rc, obj, log, w = C.run(u.dir, files=files, tag=tag)
    res = {'rc': rc, 'desc': desc, 'files': sorted(files)}
    if rc == 0 and obj:
        addr = int(fn, 16) if fn.lower().startswith('0x') else None
        res.update(judge(u, f, obj, C, addr, score))
    else:
        res['log'] = log[-300:]
    if not keep:
        shutil.rmtree(w, ignore_errors=True)
    else:
        res['work'] = w
    return res


def show(res):
    if res['rc'] is None:
        return res['desc']
    if res['rc'] != 0 or 'changed' not in res:
        return '%s -> c2 FAILED rc %s %s' % (res['desc'], res['rc'], res.get('log', '').strip().replace('\n', ' | '))
    s = '%s -> function %s' % (res['desc'], 'CHANGED' if res['changed'] else 'same')
    if res.get('before') is not None:
        s += ' (%.2f -> %.2f)' % (res['before'], res['after'])
    s += ', other functions changed %d, whole object %s' % (res['others'], 'identical' if res['same_obj'] else 'differs')
    return s


SWEEP_KINDS = 'flag,class,reorder,unname,pad,gpad,keyshift'


def sweep_jobs(d, fn, kinds):
    """op194: every single edit of the given kinds for one function -> [(kind, n, at)]"""
    F = Full(d)
    syms, _ = F.syms[F.u.find(fn).f['sy']]
    nloc = len(local_vars(syms))
    jobs = []
    for k in kinds:
        if k == 'flag':
            jobs += [(k, b, i) for i in range(nloc) for b in range(16)]
        elif k == 'class':
            jobs += [(k, v, i) for i in range(nloc) for v in range(8)]
        elif k == 'reorder':
            jobs += [(k, 0, i) for i in range(nloc - 1)]
        elif k in ('swapstmt', 'unname', 'name'):
            jobs += [(k, 0, i) for i in range(nloc if k != 'swapstmt' else 60)]
        elif k in ('localkeys', 'keyshift'):
            jobs += [(k, n, 0) for n in range(1, 64)]
        elif k in ('pad', 'gpad'):
            jobs += [(k, n, 0) for n in range(1, 12)]
    return jobs


def cmd_mutate(a):
    import c2replay as C
    sc = C.Score() if a.fn.lower().startswith('0x') and not a.no_score else None
    if a.sweep:
        # op194: one process, one scorer; edits that do not apply to the function are skipped silently
        kinds = (SWEEP_KINDS if a.kind == 'all' else a.kind).split(',')
        best = None
        for k, n, at in sweep_jobs(a.dir, a.fn, kinds):
            res = run_mut(C, a.dir, a.fn, k, n, at, a.which, sc)
            if res.get('rc') is None:
                continue
            print('%-9s n=%-2d at=%-3d %s' % (k, n, at, show(res)), flush=True)
            if res.get('after') is not None and (best is None or res['after'] > best[0]):
                best = (res['after'], res['desc'])
        if best:
            print('BEST %.2f %s' % best)
        return 0
    res = run_mut(C, a.dir, a.fn, a.kind, a.n, a.at, a.which, sc, a.keep)
    print(show(res))
    if a.keep and res.get('work'):
        print('work directory:', res['work'])
    return 0 if res['rc'] == 0 else 1


def add_commands(sub, c2replay):
    p = sub.add_parser('mutate')
    p.add_argument('dir')
    p.add_argument('--fn', required=True)
    p.add_argument('--kind', required=True)
    p.add_argument('--n', type=int, default=0)
    p.add_argument('--at', type=int, default=0)
    p.add_argument('--which', default='own')
    p.add_argument('--keep', action='store_true')
    p.add_argument('--no-score', action='store_true')
    p.add_argument('--sweep', action='store_true',
                   help='op194: run EVERY single edit of --kind (comma list, or `all` = %s), scored' % SWEEP_KINDS)
    p.set_defaults(f=cmd_mutate)
    try:
        import c2replay_force
        c2replay_force.add_commands(sub, c2replay)
    except ImportError:
        pass
