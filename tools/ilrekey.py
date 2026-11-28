"""ilrekey.py - give the symbols an IL edit created the keys the FRONT END would have given them (fe1, 2026-11-28).

  python tools/ilrekey.py SETDIR --fn 0xADDR [--span 3] [--no-other] [--jobs 1]

Why. ilsolve / c2replay_mut give every new local / label a FRESH key (above every key of the unit). The front end
(notes/workers/fe1.md, rule FE-K1) numbers a local where its declaration is parsed: the new local's key sits between the
function's other keys and every later key of the unit is one higher. Canonical IL (ildiff) ignores keys, so a source
spelling at IL distance 0 still differs from the target in key VALUES and ORDER, and c2 reads both (G10 residues,
G111 / deep10 tie keys). This tool measures whether a target's score survives front-end numbering.

For every fresh own key F of the function (own = in its sy block; fresh = above every non-own key of the unit), in
creation order: P = the predicted front-end key = 1 + the highest own non-fresh key used in the IL before F's first
occurrence (the declaration point), extended over a loop's label group. Then for each candidate position in
P-span .. P+span: every key >= pos (gl, sy, ex; in/db unless --no-other) + 1, F -> pos, c2 run, function scored.
Output: the target score with fresh keys, then one line per position (score, code same as fresh?), PRED marked.
The best predicted-position set is written to SETDIR/../rekey_0xADDR (a normal saved set).
"""
import argparse
import os
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2replay as C  # noqa: E402
import c2replay_il as IL  # noqa: E402
import c2replay_mut as M  # noqa: E402


def own_info(F, frec):
    toks, _ = F.bodies[frec.f['ex']]
    recs, _ = F.syms[frec.f['sy']]
    own, labels = set(), set()
    for r in recs:
        if 'key' in r.f and r.kind in (1, 2, 3, 7):
            own.add(r.f['key'])
            if r.kind == 3:
                labels.add(r.f['key'])
    return toks, own, labels


def fresh_keys(F, own):
    other = max(v for _, _, _, v in F.keys() if v not in own)
    return sorted(k for k in own if k > other)


def predict(toks, own, labels, fresh, fk):
    """predicted front-end key for each fresh key (list, same order)"""
    first = {}
    for i, t in enumerate(toks):
        for _, _, v in t.keys():
            first.setdefault(v, i)
    res = []
    for f in fresh:
        at = first.get(f, len(toks))
        seen = [k for k in own if k not in fresh and first.get(k, 1 << 30) < at] + [fk]
        if fk + 1 in labels:
            seen.append(fk + 1)            # the return label is made at the function head (FE-K2)
        k0 = max(seen)
        while k0 in labels and k0 + 1 in labels and first.get(k0 + 1, 1 << 30) > at:
            k0 += 1                        # the rest of a loop's label group (made with the loop, FE-K4)
        res.append(k0 + 1)
    return res


def shift_files(d, frec_name, f, pos, other=True):
    """files with key f moved to pos and every key >= pos (other than f) + 1"""
    F = M.Full(d)
    m = {}
    for _, _, _, v in F.keys():
        if v == f:
            m[v] = pos
        elif v >= pos and v < f:
            m[v] = v + 1
    # remap(): gl/sy/ex exactly; in/db by a single scan (remap's per-key find is too slow for a whole-unit shift)
    for s, off, n, v in F.keys():
        if v in m:
            F.edits.append((s, off, off + n, IL.enc('K', m[v]), False))
    files = F.files()
    nother = 0
    if other:
        enc = {}
        for old, new in m.items():
            e = IL.enc('K', old)
            if len(e) == 4:
                enc[e] = IL.enc('K', new)
        for s in F.u.data:
            if s in ('gl', 'sy', 'ex'):
                continue
            b = bytearray(files.get(s, F.u.data[s]))
            i = 0
            while i + 4 <= len(b):
                w = bytes(b[i:i + 4])
                if w in enc and len(enc[w]) == 4:
                    b[i:i + 4] = enc[w]
                    nother += 1
                    i += 4
                else:
                    i += 1
            files[s] = bytes(b)
    return files, nother


def write_set(src, files, out):
    shutil.rmtree(out, ignore_errors=True)
    shutil.copytree(src, out, ignore=shutil.ignore_patterns('w-*', '*.obj', 'src'))
    if os.path.exists(os.path.join(src, 'ref.obj')):
        shutil.copyfile(os.path.join(src, 'ref.obj'), os.path.join(out, 'ref.obj'))
    for s, b in files.items():
        open(os.path.join(out, 'il' + s), 'wb').write(b)
    return out


def score_set(d, addr, unit, sc, files=None, tag='rk'):
    rc, obj, log, w = C.run(d, files=files, tag=tag)
    s = sc.score(addr, unit, obj) if obj else None
    code = open(obj, 'rb').read() if obj else b''
    shutil.rmtree(w, ignore_errors=True)
    return rc, s, code


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('set')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--span', type=int, default=3)
    ap.add_argument('--no-other', action='store_true')
    a = ap.parse_args()
    addr = int(a.fn, 16)
    d = os.path.abspath(a.set)
    _, meta = C.load(d)
    unit = meta['unit']
    sc = C.Score()
    u = IL.Unit(d)
    frec = u.find(a.fn)
    name = frec.f['name']
    F = M.Full(d)
    frec2 = [x for x in F.u.funcs if x.f['name'] == name][0]
    toks, own, labels = own_info(F, frec2)
    fresh = fresh_keys(F, own)
    rc, s0, _ = score_set(d, addr, unit, sc)
    print('%s %s: fresh-key target score %s (rc %d); own keys %d, fresh %s' % (a.fn, unit, s0, rc, len(own), fresh))
    if not fresh:
        return
    preds = predict(toks, own, labels, fresh, frec2.f['key'])
    cur = d
    for i, (f, p) in enumerate(zip(fresh, preds)):
        # after earlier shifts, the remaining fresh keys keep their values (they are above every shifted key)
        print('  fresh key %d: predicted front-end key %d (fn key %d)' % (f, p, frec2.f['key']))
        best = None
        for pos in range(p - a.span, p + a.span + 1):
            if pos <= frec2.f['key']:
                continue
            files, nother = shift_files(cur, name, f, pos, not a.no_other)
            rc, s, _ = score_set(cur, addr, unit, sc, files, tag='rk%d' % pos)
            print('    pos %d%s: score %s rc %d (other-file keys %d)' % (pos, ' PRED' if pos == p else '', s, rc, nother))
            if pos == p:
                best = files
        out = os.path.join(os.path.dirname(d), 'rekey_%s_%d' % (a.fn, i))
        cur = write_set(cur, best, out)
    print('  front-end-numbered set: %s' % cur)


if __name__ == '__main__':
    main()
