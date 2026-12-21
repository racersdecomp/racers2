"""classstatics.py - every PS2 CLASS STATIC data member (LR2.MAP) mapped to a PC address and to our name (g10r4).

  python tools/ps2/classstatics.py [--db build/ps1] [--src src] [--tsv OUT]

Same evidence as filestatics.py (ps2x1), keyed by the static's qualified name instead of (name, file), because a
class static is referenced from many files:
  * refs: PS2 functions whose relocations name `Class::Static`; their HIGH/MEDIUM-matched PC functions vote for
    every PC data address they reference (an address many unrelated PC functions use = shared pool, discounted);
    the PC address with the most votes wins when it has >= 2 votes or is the only data reference left;
  * bytes: a .data/.sdata/.rodata object with distinctive contents found exactly once in the PC .rdata/.data.
Dead-stripped statics (the map's unreferenced-symbol list: static consts folded by Metrowerks, no PS2 address) are
listed as DEAD with no candidate; map them by value + usage by hand.
Output: one row per static: file, class, static, PS2 section/size, PC address, evidence, our declaration.
Derived names only; nothing from the PS2 files is copied. Inputs are the git-ignored build/ps1/*.json.
"""
import argparse, collections, json, os, re, sys

ROOT0 = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ROOT0)
from filestatics import PE, content_candidates, distinctive, our_globals  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(ROOT0))
MAPF = os.path.join(os.path.dirname(ROOT), 'lr2-ps2-extract', 'LR2.MAP')
DEAD = re.compile(r'^\t([A-Za-z_]\w*?)__(\d+)([A-Za-z_]\w*)\t\((.*?)\s*\)$')


def dead_statics():
    out = []
    p = MAPF if os.path.exists(MAPF) else os.path.join((os.environ.get('LR2_PS2_EXTRACT') or (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))) + '-ps2-extract'), 'LR2.MAP')
    for ln in open(p, encoding='latin-1'):
        m = DEAD.match(ln.rstrip('\n'))
        if m and len(m.group(3)) == int(m.group(2)) and not m.group(1).startswith(('.', '@', '__')):
            out.append((m.group(4), m.group(3), m.group(1)))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--db', default=os.path.join(ROOT, 'build', 'ps1'))
    ap.add_argument('--src', default=os.path.join(ROOT, 'src'))
    ap.add_argument('--tsv')
    a = ap.parse_args()
    ps2 = json.load(open(os.path.join(a.db, 'ps2db.json')))
    pc = json.load(open(os.path.join(a.db, 'pcdb.json')))
    mt = json.load(open(os.path.join(a.db, 'matches.json')))
    pcf = {f['addr']: f for f in pc['funcs']}
    pair = {p['ps2']: p['pc'] for p in mt['pairs'] if p['band'] in ('HIGH', 'MEDIUM')}
    pop = collections.Counter()
    for f in pc['funcs']:
        for d in set(f.get('data', [])):
            pop[d] += 1
    refs = collections.defaultdict(set)
    for f in ps2['funcs']:
        for d in set(f.get('data', [])):
            refs[d].add(f['addr'])
    objs = [o for o in ps2['objs'] if '::' in o['name'] and o['sec'] in ('.data', '.sdata', '.bss', '.sbss', '.rodata')
            and '(' not in o['name'] and not o['name'].split('::')[-1].startswith(('@', '__vt'))]
    import elf32
    elf = elf32.Elf32(os.path.join((os.environ.get('LR2_PS2_EXTRACT') or (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))) + '-ps2-extract'), 'SLUS_200.42'))
    blobs = list(PE(os.path.join((os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))), 'iso', 'install', 'LEGO Racers 2.exe')).blob())
    ours = our_globals(a.src)
    rows = []
    for o in sorted(objs, key=lambda o: (o['file'], o['name'])):
        cls, name = o['name'].rsplit('::', 1)
        fs = [pair[x] for x in refs.get(o['name'], ()) if x in pair]
        votes = collections.Counter()
        for p in fs:
            for d in set(pcf[p].get('data', [])) if p in pcf else ():
                if pop[d] <= max(4, 3 * len(fs)):
                    votes[d] += 1
        cand, how = None, 'refs%d/%d' % (len(fs), len(refs.get(o['name'], ())))
        top = votes.most_common(3)
        if top and (len(top) == 1 or top[0][1] > top[1][1]) and (top[0][1] >= 2 or len(fs) == 1):
            cand = top[0][0]
            how += ' v%d' % top[0][1]
            if len(top) > 1:
                how += ' (next %#x v%d)' % top[1]
        elif top:
            how += ' TIE ' + ' '.join('%#x:v%d' % t for t in top)
        b = None
        if o['sec'] in ('.rodata', '.data', '.sdata') and o.get('size'):
            try:
                b = elf.read(o['addr'], o['size'])
            except Exception:
                b = None
        if b is not None and distinctive(b):
            cc = content_candidates(blobs, b)
            if cand is not None and cand in cc:
                how += '+bytes'
            elif cand is None and len(cc) == 1:
                cand, how = cc[0], how + ' bytes'
            elif cc:
                how += ' bytes*%d' % len(cc)
        our = ours.get(cand) if cand is not None else None
        rows.append((o['file'], cls, name, '%s/%d' % (o['sec'], o.get('size') or 0),
                     '%#x' % cand if cand is not None else '-', how, ('%s (%s)' % our) if our else '-'))
    for f, cls, name in dead_statics():
        rows.append((f, cls, name, 'DEAD', '-', 'dead-stripped', '-'))
    rows.sort()
    out = open(a.tsv, 'w') if a.tsv else sys.stdout
    for r in rows:
        out.write('\t'.join(r) + '\n')


if __name__ == '__main__':
    main()
