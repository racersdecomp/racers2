"""filestatics.py - real names of FILE-STATIC data (and functions) from the PS2 link map, mapped to PC addresses (ps2x1).

  python tools/ps2/filestatics.py [--db build/ps1] [--src src] [--out FILE] [--all]

The Metrowerks map lists `Name (object,local) found in File.cpp` for every file-scope static of a game file
(anonymous literals are `@NNN`, function-local statics `Name$NNN`, both skipped here; function-local ones are
tools/ps2/staticnames.py's job). For each named file static S:
  * PS2 functions referencing S: ps2db.json `data` lists (relocations);
  * their matched PC functions (matches.json, HIGH/MEDIUM only);
  * PC candidates = data addresses (pcdb.json `data`) common to ALL those PC functions, minus addresses that
    many unrelated functions use (shared constant pools) -> unique candidate = the PC address of S.
Then it looks the address up in our src (`// GLOBAL: LEGORACERS2 0x...` + the declaration on the next line)
and prints: original file, PS2 name, PC address, confidence (number of agreeing functions), our name.
Header-defined statics repeated in many files (NoName, MF_IntoRunTime/Blend: one copy per including file) are
reported as a count only.
Inputs: build/ps1/*.json (ps2db.py / pcdb.py / ps2match.py outputs, git-ignored). Derived names only.
"""
import argparse, collections, json, os, re, struct, sys

ROOT0 = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ROOT0)


class PE:
    def __init__(self, path):
        d = self.data = open(path, 'rb').read()
        e = struct.unpack_from('<I', d, 0x3c)[0]
        nsec, osz = struct.unpack_from('<H', d, e + 6)[0], struct.unpack_from('<H', d, e + 20)[0]
        self.base = struct.unpack_from('<I', d, e + 24 + 28)[0]
        self.secs = []
        for i in range(nsec):
            o = e + 24 + osz + 40 * i
            name = d[o:o + 8].rstrip(bytes(1)).decode()
            vsz, va, rsz, raw = struct.unpack_from('<IIII', d, o + 8)
            self.secs.append((name, self.base + va, min(vsz, rsz), raw))

    def blob(self, names=('.rdata', '.data')):
        for n, va, sz, raw in self.secs:
            if n in names:
                yield va, self.data[raw:raw + sz]


def content_candidates(pe_blobs, b):
    out = []
    for va, blob in pe_blobs:
        i = blob.find(b)
        while i >= 0:
            if (va + i) % 4 == 0:
                out.append(va + i)
            i = blob.find(b, i + 1)
    return out


def distinctive(b):
    if len(b) < 4 or not any(b):
        return False
    words = set(b[i:i + 4] for i in range(0, len(b) - 3, 4))
    return len(b) >= 8 or b not in (struct.pack('<f', 1.0), struct.pack('<f', 0.5), struct.pack('<i', 1))

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def our_globals(srcdir):
    out = {}
    pat = re.compile(r'//\s*GLOBAL:\s*LEGORACERS2\s+0x([0-9a-fA-F]+)')
    for dp, _, fs in os.walk(srcdir):
        for f in fs:
            if not f.endswith(('.cpp', '.h')):
                continue
            p = os.path.join(dp, f)
            lines = open(p, encoding='latin-1').read().split('\n')
            for i, ln in enumerate(lines):
                m = pat.search(ln)
                if m:
                    decl = ''
                    for j in range(i + 1, min(i + 4, len(lines))):
                        if lines[j].strip() and not lines[j].strip().startswith('//'):
                            decl = lines[j].strip()
                            break
                    mm = re.search(r'([A-Za-z_]\w*)\s*(\[[^\]]*\])*\s*(=|;|\(|$)', decl.split('=')[0] + ';')
                    out[int(m.group(1), 16)] = (mm.group(1) if mm else decl[:40], os.path.relpath(p, srcdir))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--db', default=os.path.join(ROOT, 'build', 'ps1'))
    ap.add_argument('--src', default=os.path.join(ROOT, 'src'))
    ap.add_argument('--all', action='store_true', help='also list statics without a PC candidate')
    a = ap.parse_args()
    ps2 = json.load(open(os.path.join(a.db, 'ps2db.json')))
    pc = json.load(open(os.path.join(a.db, 'pcdb.json')))
    mt = json.load(open(os.path.join(a.db, 'matches.json')))
    pcf = {f['addr']: f for f in pc['funcs']}
    pair = {p['ps2']: p['pc'] for p in mt['pairs'] if p['band'] in ('HIGH', 'MEDIUM')}
    # file statics: map objs with local binding are not flagged in ps2db; use names: no '@', no '$'
    objs = [o for o in ps2['objs'] if o.get('file', '').endswith('.cpp') and not o['name'].startswith(('@', '.'))
            and '$' not in o['name']]
    local_names = set()
    mapf = os.path.join(os.environ.get('LR2_PS2_EXTRACT', os.path.join(os.path.dirname(ROOT), 'lr2-ps2-extract')), 'LR2.MAP')
    if not os.path.exists(mapf):
        mapf = os.path.join((os.environ.get('LR2_PS2_EXTRACT') or (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))) + '-ps2-extract'), 'LR2.MAP')
    for ln in open(mapf, encoding='latin-1'):
        m = re.search(r'\]\s+(.*?) \((object|func),local\) found in (.*?\.cpp)', ln)
        if m:
            local_names.add((m.group(1), m.group(3)))
    hdr = collections.Counter(n for n, f in local_names)
    # PC data-address popularity (shared pools)
    pop = collections.Counter()
    for f in pc['funcs']:
        for d in set(f.get('data', [])):
            pop[d] += 1
    refs = collections.defaultdict(list)  # (name, file) -> ps2 funcs
    for f in ps2['funcs']:
        for d in set(f.get('data', [])):
            refs[(d, f.get('file'))].append(f['addr'])
    ours = our_globals(a.src)
    import elf32
    elf = elf32.Elf32(os.path.join((os.environ.get('LR2_PS2_EXTRACT') or (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))) + '-ps2-extract'), 'SLUS_200.42'))
    blobs = list(PE(os.path.join((os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))), 'iso', 'install', 'LEGO Racers 2.exe')).blob())
    rows, nocand = [], []
    seen = set()
    for o in objs:
        key = (o['name'], o['file'])
        if key not in local_names or key in seen or hdr[o['name']] > 3:
            continue
        seen.add(key)
        fs = [pair[x] for x in refs.get(key, []) if x in pair]
        cand = None
        for p in fs:
            ds = set(pcf[p].get('data', [])) if p in pcf else set()
            cand = ds if cand is None else cand & ds
        cand = sorted(c for c in (cand or ()) if pop[c] <= max(3, 2 * len(fs)))
        how = 'refs%d' % len(fs)
        b = None
        if o['sec'] in ('.rodata', '.data', '.sdata') and o.get('size'):
            try:
                b = elf.read(o['addr'], o['size'])
            except Exception:
                b = None
        if b is not None and distinctive(b):
            cc = content_candidates(blobs, b)
            if cand and cc:
                both = sorted(set(cand) & set(cc))
                if both:
                    cand, how = both, how + '+bytes'
            elif not cand and len(cc) == 1:
                cand, how = cc, 'bytes'
            elif not cand and cc:
                cand, how = cc, 'bytes*%d' % len(cc)
        if len(cand) == 1:
            rows.append((o['file'], o['name'], cand[0], how, o.get('size'), ours.get(cand[0])))
        else:
            nocand.append((o['file'], o['name'], len(refs.get(key, [])), len(fs), len(cand)))
    print('file statics (named, non-header): %d; mapped to a unique PC address: %d' % (len(seen), len(rows)))
    print('header statics (one copy per including file): %s' % ', '.join('%s x%d' % (n, c) for n, c in hdr.most_common() if c > 3))
    print()
    print('| original file | PS2 name | PC addr | evidence | ps2 size | ours |')
    print('|---|---|---|---|---|---|')
    for r in sorted(rows):
        o = r[5]
        print('| %s | %s | %#x | %s | %s | %s |' % (r[0], r[1], r[2], r[3], r[4], ('%s (%s)' % o) if o else '-'))
    if a.all:
        print('\nno unique PC candidate (file, name, ps2 refs, matched refs, candidates):')
        for r in sorted(nocand):
            print('  %s | %s | %d %d %d' % r)
    fl = sorted(n for n, f in local_names if '(' not in n and not n.startswith('__sinit') and n in
                {x['name'] for x in ps2['funcs']})
    print('\nfile-static functions:', ', '.join(fl))


if __name__ == '__main__':
    main()
