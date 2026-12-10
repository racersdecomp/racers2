"""ps2members.py (hdr28) - the COMPLETE PS2 member-function set per class (linked ps2db.json + the link map's
unreferenced list) against our header declarations, so a headers-as-a-system sweep is mechanical.

  python tools/ps2/ps2members.py [header.h ...] [--class cFoo] [--missing] [--rank] [--tsv]
  (run from the worktree root; needs build/ps1/ps2db.json and build/ps1/pcdb.json, see g10cands.py)

Per our class (ours -> PS2 class via ps2_names.md (a) HIGH/MEDIUM, else the same name) every PS2 member is one row:
  DECL      the method name is declared in our class body (ctor = class name, dtor = ~name); with overloads the
            PS2 overload count must not exceed ours (else the extra ones are MISSING with note "overload")
  MAPPED    a PC function paired to it (ps2_names.md (d) / ps2_unref_names.tsv) is declared in the class under a FUN_/
            VTable name. HINT only: hdr27 found the pairing labels wrong in ~8 cases; confirm by call chain (pcdb).
  VIRT      PS2 virtual (vtable slot): assumed present as a VTable0x.. slot declaration
  AMBIG     g10cands: an unpaired FUN_ of the same arity may be it - resolve by hand (dossier.py / pcdb callers)
            (copy ctor: makes the class non-POD -> by-value returns change)
  MISSING   not declared: candidate for the complete-set batch (weight w = 1 + params, vc6_g10.md section 2)
Flags: L = linked on PS2 (U = unreferenced / dead-stripped), M = multidef (header inline on PS2), RISK = would change
codegen if declared (dtor: EH in ctors/owners; operator: overload resolution) -> LEAD only, never batch it blind.
--rank prints, per header: G10-sensitive units that include it, below-100 rows (build/reccmp.json) whose unit includes
it, missing members and their weight. Derived names only (no PS2 addresses or bytes are printed).
"""
import argparse, collections, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import g10cands as g
import unref

ROOT = os.getcwd()
SRC = os.path.join(ROOT, 'src')


def split_sig(sig):
    head = sig[:sig.index('(')]
    cls, meth = head.rsplit('::', 1)
    return cls, meth


def ps2_members():
    """PS2 class -> {sig: flags}"""
    ps2, by_addr, sig_pc, pc_sig, cls_map, callers = g.load()
    db = json.load(open(os.path.join(ROOT, 'build/ps1/ps2db.json')))
    virt = set()
    for v in db['vtables'].values():
        for s in v.get('slots') or []:
            if s:
                virt.add(s)
    out = collections.defaultdict(dict)
    for f in db['funcs']:
        n = f['name']
        if '::' not in n or '(' not in n or n.startswith(('@', '__')):
            continue
        try:
            c, m = split_sig(n)
        except ValueError:
            continue
        fl = 'L' + ('M' if f.get('bind') == 'multidef' else '') + ('V' if f['addr'] in virt else '')
        out[c][n] = fl
    for name, fil in unref.unref_syms():
        if '__' not in name:
            continue
        d = unref.demangle(name)
        if '::' not in d or '(' not in d:
            continue
        try:
            c, m = split_sig(d)
        except ValueError:
            continue
        out[c].setdefault(d, 'U')
    return out, sig_pc, cls_map


def decl_names(body):
    """method name -> number of declarations in the class body (top level of the body only, roughly)"""
    cnt = collections.Counter()
    # strip nested bodies of inline functions so calls inside them do not count as declarations
    flat, depth = [], 0
    for ch in body:
        if ch == '{':
            depth += 1
            if depth == 1:
                flat.append(';')
            continue
        if ch == '}':
            depth -= 1
            continue
        if depth == 0:
            flat.append(ch)
    flat = ''.join(flat)
    flat = re.sub(r'//[^\n]*', '', flat)
    arity = collections.defaultdict(list)
    for m in re.finditer(r'(~?\b\w+)\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)', flat):
        cnt[m.group(1)] += 1
        args = m.group(2).strip()
        arity[m.group(1)].append(0 if args in ('', 'void') else args.count(',') + 1)
    return cnt, flat, arity


def g10_status(hdrs):
    """(ours, sig) -> SAME/NEW/AMBIG/PCONLY + why, from g10cands (pairing + PS2-caller resolution)"""
    import subprocess
    out = {}
    r = subprocess.run([sys.executable, os.path.join(HERE, 'g10cands.py')] + list(hdrs) + ['--tsv'],
                       capture_output=True, text=True, errors='replace')
    for l in r.stdout.splitlines():
        t = l.split('\t')
        if len(t) >= 8:
            out[(t[2], t[3])] = (t[7], t[8] if len(t) > 8 else '')
    return out


def scan(headers=None, only_class=None):
    members, sig_pc, cls_map = ps2_members()
    rows = []
    hint = ''
    hdrs = headers or sorted(f for f in os.listdir(SRC) if f.endswith('.h'))
    g10s = g10_status(hdrs)
    for h in hdrs:
        text = open(os.path.join(SRC, h), errors='replace').read()
        for ours, body in g.classes(text).items():
            pcls = cls_map.get(ours, ours)
            if only_class and only_class not in (ours, pcls):
                continue
            if pcls not in members:
                continue
            cnt, flat, arity = decl_names(body)
            lowbody = body.lower()
            bymeth = collections.defaultdict(list)
            for sig, fl in members[pcls].items():
                bymeth[split_sig(sig)[1]].append((sig, fl))
            for meth, sigs in sorted(bymeth.items()):
                if meth.startswith('__') or meth.startswith('@'):
                    continue
                ourname = ours if meth == pcls else ('~' + ours if meth == '~' + pcls else meth)
                have = cnt.get(ourname, 0)
                left = list(arity.get(ourname, []))
                matched = set()
                for sig, fl in sigs:              # overloads: pair by parameter count first
                    n = unref.nparams(sig) or 0
                    if n in left:
                        left.remove(n)
                        matched.add(sig)
                extra = len(left)                 # our declarations with no same-arity PS2 overload
                for i, (sig, fl) in enumerate(sorted(sigs)):
                    w = 1 + (unref.nparams(sig) or 0)
                    risk = meth.startswith('~') or 'operator' in meth or \
                        (meth == pcls and re.search(r'\(const %s&\)' % re.escape(pcls), sig) is not None)
                    pcs = sorted(sig_pc.get(sig, set()))
                    mapped = [a for a in pcs if ('%08x' % a) in lowbody or ('0x%x' % a) in lowbody]
                    if 'V' in fl:
                        st = 'VIRT'
                    elif sig in matched:
                        st = 'DECL'
                    elif extra > 0:
                        extra -= 1
                        st = 'DECL'
                    elif mapped:
                        st = 'MAPPED'
                    else:
                        st = 'MISSING'
                    gs, gwhy = g10s.get((ours, sig), ('', ''))
                    if st == 'MISSING' and gs == 'SAME':
                        st, pcs = 'MAPPED', pcs
                        hint = gwhy
                    elif st == 'MISSING' and gs == 'AMBIG':
                        st = 'AMBIG'
                    if st not in ('MAPPED', 'AMBIG') or not gs:
                        hint = ' '.join('0x%x' % a for a in pcs)
                    note = ('overload %d/%d' % (have, len(sigs))) if (st == 'MISSING' and have) else ''
                    rows.append(dict(h=h, ours=ours, pcls=pcls, sig=sig, fl=fl, st=st, w=w, risk=risk,
                                     note=note, hint=hint))
    return rows


def below100():
    p = os.path.join(ROOT, 'build', 'reccmp.json')
    if not os.path.exists(p):
        return []
    j = json.load(open(p))
    data = j.get('data', j) if isinstance(j, dict) else j
    out = []
    for r in data:
        if not isinstance(r, dict):
            continue
        a = r.get('address') or r.get('orig_addr')
        m = r.get('matching')
        if a and m is not None and float(m) < 1.0:
            out.append(int(a, 16) if isinstance(a, str) else a)
    return out


def unit_of_addrs(addrs):
    want = set(addrs)
    units = collections.Counter()
    for f in os.listdir(SRC):
        if not f.endswith('.cpp'):
            continue
        t = open(os.path.join(SRC, f), errors='replace').read()
        for a in re.findall(r'(?:FUNCTION): LEGORACERS2 (0x[0-9a-fA-F]+)', t):
            if int(a, 16) in want:
                units[f] += 1
    return units


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('headers', nargs='*')
    ap.add_argument('--class', dest='cls')
    ap.add_argument('--missing', action='store_true')
    ap.add_argument('--rank', action='store_true')
    ap.add_argument('--tsv', action='store_true')
    a = ap.parse_args()
    rows = scan(a.headers or None, a.cls)
    if a.rank:
        sens = set()
        scanf = os.path.join(ROOT, 'tools', 'g10_scan.tsv')
        if os.path.exists(scanf):
            sens = set(re.findall(r'\b(\w+\.cpp)\b', open(scanf, errors='replace').read()))
        clos = {u: g.includes(u) for u in os.listdir(SRC) if u.endswith('.cpp')}
        bunits = unit_of_addrs(below100())
        per = collections.defaultdict(lambda: [0, 0, 0, set()])
        for r in rows:
            if r['st'] == 'MISSING':
                p = per[r['h']]
                if r['risk']:
                    p[2] += 1
                    continue
                p[0] += 1
                p[1] += r['w']
                p[3].add(r['ours'])
        out = []
        for h, (n, w, risk, cl) in per.items():
            su = sorted(u for u in sens if h in clos.get(u, ()))
            nb = sum(c for u, c in bunits.items() if h in clos.get(u, ()))
            out.append((nb, n, h, w, risk, su, sorted(cl)))
        print('%-24s %5s %4s %4s %4s  %-60s %s' % ('header', 'rows<100', 'miss', 'w', 'risk', 'G10 units', 'classes'))
        for nb, n, h, w, risk, su, cl in sorted(out, key=lambda x: (-x[0] * x[1], x[2])):
            if not n:
                continue
            print('%-24s %5d %4d %4d %4d  %-60s %s' % (h, nb, n, w, risk, ','.join(x[:-4] for x in su),
                                                   ','.join(cl)[:80]))
        return
    cur = None
    for r in rows:
        if a.missing and r['st'] != 'MISSING':
            continue
        if a.tsv:
            print('\t'.join([r['h'], r['ours'], r['pcls'], r['st'], r['fl'], str(r['w']),
                             'RISK' if r['risk'] else '', r['sig'], r['hint'], r['note']]))
            continue
        k = (r['h'], r['ours'])
        if k != cur:
            cur = k
            print('== %s  %s (PS2 %s)' % (r['h'], r['ours'], r['pcls']))
        print('  %-7s %-3s w=%d %-4s %-80s %s %s' % (r['st'], r['fl'], r['w'], 'RISK' if r['risk'] else '',
                                                    r['sig'][:80], r['hint'], r['note']))


if __name__ == '__main__':
    main()
