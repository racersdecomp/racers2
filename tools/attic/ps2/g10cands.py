"""g10cands.py (gten1 lister, resolution by gten2 2026-12-07) - PS2-named member functions our headers do not
declare, with their G10 symbol weight, as REAL count sources for the G10 header system (tools/g10solve.py --system).

usage: python tools/ps2/g10cands.py [header.h ...] [--unit X.cpp] [--status NEW,PCONLY,...] [--tsv]
  (run from the worktree root; needs build/ps1/ps2db.json (tools/ps2/ps2db.py) and build/ps1/pcdb.json
   (tools/ps2/pcdb.py))
  --unit X.cpp   only headers in X.cpp's include closure; also prints, per header, which G10-sensitive units
                 (tools/g10_scan.tsv) see it - a header only X sees moves X alone
  --status       keep only these statuses (default: all)

A candidate is a non-virtual PS2 method Class::M(...) of a PS2 class our header defines (our -> PS2 class map:
ps2_names.md (a), HIGH/MEDIUM) whose method name our class body does not contain. Weight = 1 + parameters (a member
function declaration, vc6_g10.md section 2). Each candidate is RESOLVED against the PC binary:
  SAME     the PS2 method IS a function our class already declares under another name (FUN_/VTable): via the PS2 ->
           PC pairing (ps2_names.md (d), ps2_unref_names.tsv) or via callers (PS2 callers, paired to PC, call our
           FUN_). Its count is already in the header: NOT a count source. Renaming it changes nothing for G10.
  PCONLY   the PS2 method is paired to a PC function our tree does not declare at all: declaring it (FUN_ name or the
           PS2 name) is a true declaration, the body is a later task.
  NEW      no PC function is paired and no unpaired FUN_ of the class could be it: the PC build dropped or inlined it;
           declaring it is a true PS2 declaration (like gten1's SetBestBonusTime).
  AMBIG    our class has unpaired FUN_s of the same arity that the callers neither confirm nor exclude: resolve by
           hand (tools/ps2/dossier.py on the FUN_) before using the count.
Never add a declaration without this kind of evidence: a declaration added only for its count is a pad (device).
"""
import argparse, collections, json, os, re, sys

ROOT = os.getcwd()
SRC = os.path.join(ROOT, 'src')
NOTES = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))) + '/notes'


def nparams(sig):
    p = sig[sig.index('(') + 1:sig.rindex(')')].strip()
    if p in ('', 'void'):
        return 0
    depth, n = 0, 1
    for ch in p:
        if ch in '<(':
            depth += 1
        elif ch in '>)':
            depth -= 1
        elif ch == ',' and depth == 0:
            n += 1
    return n


def classes(text):
    """top-level class/struct bodies: name -> body text"""
    out = {}
    for m in re.finditer(r'^(?:class|struct)\s+(\w+)[^;{]*\{', text, re.M):
        i, depth = m.end(), 1
        while depth and i < len(text):
            depth += {'{': 1, '}': -1}.get(text[i], 0)
            i += 1
        out[m.group(1)] = text[m.end():i]
    return out


def includes(name, seen=None):
    seen = set() if seen is None else seen
    p = os.path.join(SRC, name)
    if name in seen or not os.path.exists(p):
        return seen
    seen.add(name)
    for inc in re.findall(r'^\s*#\s*include\s+"([^"]+)"', open(p, errors='replace').read(), re.M):
        includes(inc, seen)
    return seen


def load():
    db = json.load(open(os.path.join(ROOT, 'build/ps1/ps2db.json')))
    pc = json.load(open(os.path.join(ROOT, 'build/ps1/pcdb.json')))
    virt = set()
    for v in db['vtables'].values():
        for s in v.get('slots') or []:
            if s:
                virt.add(s)
    ps2 = {}            # sig -> kind, file, ps2 addr
    ps2_by_addr = {}
    for f in db['funcs']:
        n = f['name']
        ps2_by_addr[f['addr']] = f
        if '::' in n and '(' in n:
            ps2[n] = ('V' if f['addr'] in virt else f.get('bind', '?'), f['file'], f['addr'])
    sig_pc = collections.defaultdict(set)   # PS2 sig -> PC addrs
    pc_sig = {}                             # PC addr -> PS2 sig
    for l in open(os.path.join(NOTES, 'ps2_unref_names.tsv'), encoding='utf-8', errors='replace'):
        t = l.rstrip('\n').split('\t')
        if len(t) > 3 and t[0].startswith('0x') and '(' in t[2]:
            if '::' in t[2]:
                ps2.setdefault(t[2], ('unref', t[3], None))
            sig_pc[t[2]].add(int(t[0], 16))
            pc_sig[int(t[0], 16)] = t[2]
    cls_map, sec = {}, None
    for l in open(os.path.join(NOTES, 'ps2_names.md'), encoding='utf-8', errors='replace'):
        if l.startswith('## '):
            sec = l[3:6]
            continue
        if not l.startswith('| '):
            continue
        c = [x.strip() for x in l.strip().strip('|').split('|')]
        if sec == '(a)' and len(c) > 4 and c[4] in ('HIGH', 'MEDIUM'):
            cls_map[c[0]] = c[1]
        if sec == '(d)' and c[0].startswith('0x') and len(c) > 4:
            a = int(c[0], 16)
            pc_sig[a] = c[2]
            sig_pc[c[2]].add(a)
    pc_callers = {f['addr']: set(f.get('callers') or []) for f in pc['funcs']}
    return ps2, ps2_by_addr, sig_pc, pc_sig, cls_map, pc_callers


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('headers', nargs='*')
    ap.add_argument('--unit')
    ap.add_argument('--status')
    ap.add_argument('--tsv', action='store_true')
    a = ap.parse_args()
    ps2, ps2_by_addr, sig_pc, pc_sig, cls_map, pc_callers = load()

    srctext = ''
    for f in os.listdir(SRC):
        if f.endswith(('.cpp', '.h', '.inl')):
            srctext += open(os.path.join(SRC, f), errors='replace').read()
    present = set(int(x, 16) for x in re.findall(r'(?:FUNCTION|STUB): LEGORACERS2 (0x[0-9a-fA-F]+)', srctext))
    present |= set(int(x, 16) for x in re.findall(r'FUN_00([0-9a-f]{6})', srctext))

    # sensitive units (g10_scan.tsv first column = unit or fn; take every *.cpp token)
    sens = set()
    scan = os.path.join(ROOT, 'tools', 'g10_scan.tsv')
    if os.path.exists(scan):
        sens = set(re.findall(r'\b(\w+\.cpp)\b', open(scan, errors='replace').read()))
    seen_by = collections.defaultdict(set)
    for u in sens:
        for h in includes(u):
            seen_by[h].add(u)

    if a.headers:
        hdrs = a.headers
    elif a.unit:
        hdrs = sorted(h for h in includes(a.unit) if h.endswith('.h'))
    else:
        hdrs = sorted(f for f in os.listdir(SRC) if f.endswith('.h'))
    want = set(a.status.split(',')) if a.status else None
    total = collections.Counter()

    for h in hdrs:
        text = open(os.path.join(SRC, h), errors='replace').read()
        rows = []
        for ours, body in classes(text).items():
            pcls = cls_map.get(ours, ours)
            for sig, (kind, pfile, paddr) in ps2.items():
                if not sig.startswith(pcls + '::') or kind == 'V':
                    continue
                meth = sig[len(pcls) + 2:sig.index('(')]
                if meth.startswith(('__', '~', '@')) or meth == pcls or 'operator' in meth:
                    continue
                if re.search(r'\b%s\s*\(' % re.escape(meth), body):
                    continue
                n = 1 + nparams(sig)
                pcs = sig_pc.get(sig, set())
                status, why = None, ''
                if pcs & present:
                    status, why = 'SAME', ' '.join('0x%x' % x for x in sorted(pcs & present)) + ' (paired)'
                elif pcs:
                    status, why = 'PCONLY', ' '.join('0x%x' % x for x in sorted(pcs))
                else:
                    open_funs = []
                    for addr, args in re.findall(r'\bFUN_00([0-9a-f]{6})\s*\(([^)]*)\)', body):
                        ar = 0 if args.strip() in ('', 'void') else args.count(',') + 1
                        fa = int(addr, 16)
                        if ar != n - 1 or fa in pc_sig:
                            continue          # other arity, or paired to another PS2 function
                        open_funs.append(fa)
                    # callers: PS2 callers paired to PC must call the FUN_
                    ps2_callers = ps2_by_addr[paddr]['callers'] if paddr in ps2_by_addr else []
                    pc_of_callers = set()
                    for c in ps2_callers:
                        cf = ps2_by_addr.get(c)
                        if cf:
                            pc_of_callers |= sig_pc.get(cf['name'], set())
                    confirm, keep = [], []
                    for fa in sorted(set(open_funs)):
                        cs = pc_callers.get(fa, set())
                        if pc_of_callers and cs & pc_of_callers:
                            confirm.append(fa)
                        elif pc_of_callers and cs and not (cs & pc_of_callers):
                            continue          # PC callers known and disjoint from the PS2 callers' pairs
                        else:
                            keep.append(fa)
                    if confirm:
                        status, why = 'SAME', ' '.join('FUN_%08x' % x for x in confirm) + ' (callers)'
                    elif keep:
                        status, why = 'AMBIG', ' '.join('FUN_%08x' % x for x in keep)
                    else:
                        status = 'NEW'
                if want and status not in want:
                    continue
                rows.append((ours, sig, kind, pfile, n, status, why))
        if not rows:
            continue
        usable = sum(r[4] for r in rows if r[5] in ('NEW', 'PCONLY'))
        for r in rows:
            total[r[5]] += r[4]
        su = ','.join(sorted(seen_by.get(h, ()))) or '-'
        if a.tsv:
            for r in sorted(rows):
                print('\t'.join([h, su, r[0], r[1], r[2], r[3], str(r[4]), r[5], r[6]]))
            continue
        print('== %s  usable weight %d  (sensitive units seeing it: %s)' % (h, usable, su))
        for r in sorted(rows, key=lambda r: (r[5], r[0], r[1])):
            print('  %-6s %-22s w=%d %-6s %-26s %s%s' % (r[5], r[0], r[4], r[2], r[3][:26], r[1],
                                                       ('   [' + r[6] + ']') if r[6] else ''))
    if not a.tsv:
        print('-- totals by status (weight):', dict(total))


if __name__ == '__main__':
    main()
