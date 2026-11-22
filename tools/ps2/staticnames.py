#!/usr/bin/env python
"""staticnames.py - candidate REAL names for a unit's function-local statics, for `tools/staticorder.py solve`.

A function-local static's .bss position is the hash bucket of its decorated name (rule D10), which carries four
identifier kinds: static name, enclosing function, class, type names (rule D32). This script collects what the
PS2 symbol data knows about each (derived facts only: names; nothing is copied from the PS2 files):
  function + class  notes/ps2_names.md section (d) row of the function (our name -> PS2 name), section (a) classes
  type names        section (a) class map applied to every identifier in the key (sName24 -> String24 ...)
  static names      the PS2 function's data references `<Name>$<id>` (Metrowerks numbers them in declaration
                    order), mapped onto our statics of that function in source order when the counts agree
and writes one `<unit>.names` file (lines `old=new`) per unit plus a report of what is still a placeholder.

usage: python tools/ps2/staticnames.py BUILD OUTDIR [unit ...] [--ps2db PATH]
  BUILD   build directory (objects under CMakeFiles/lr2.dir/src); OUTDIR gets <unit>.names
  ps2db   default $LR2_PS2DB or <shared>/../lr2-wt/ps1/build/ps1/ps2db.json (local, never committed)
Unresolved kinds are listed per unit: FUNC (no PS2 row), CLASS / TYPE (no class mapping), STATIC (count mismatch
or the PS2 function references no named statics).
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import staticorder  # noqa: E402

SHARED = os.environ.get('LR2_SHARED') or ROOT
PLACEHOLDER = re.compile(r'^(FUN_[0-9a-f]{8}|VTable0x[0-9a-f]+|[cs]Unk\w*|cGmObj\w*|s_[0-9a-f]{6}|\w*0x[0-9a-f]+\w*)$')


def load_ps2_names():
    path = os.path.join(SHARED, 'notes', 'ps2_names.md')
    classes, funcs = {}, {}
    sec = ''
    for ln in open(path, encoding='utf-8'):
        if ln.startswith('## '):
            sec = ln[3:6]
            continue
        c = [x.strip() for x in ln.strip().strip('|').split('|')]
        if sec == '(a)' and len(c) >= 5 and c[0] not in ('our class', '---') and c[4] in ('HIGH', 'MEDIUM', 'LOW'):
            classes[c[0]] = (c[1], c[4])
        elif sec == '(d)' and len(c) >= 5 and c[0].startswith('0x'):
            funcs[c[1]] = (int(c[0], 16), c[2], c[4])
    return classes, funcs


def ps2_statics(db, ps2name):
    """Named statics a PS2 function references, in declaration (id) order; True per name if it has an init flag."""
    for f in db['funcs']:
        if f['name'] == ps2name:
            ids = {}
            for d in f.get('data') or []:
                m = re.match(r'^([A-Za-z_]\w*)\$(\d+)$', d)
                if m and m.group(1) != 'init':
                    ids[int(m.group(2))] = m.group(1)
            return [ids[i] for i in sorted(ids)]
    return None


def source_order(unit, addr, names):
    """Our static names of the function annotated with `addr`, in source order."""
    path = os.path.join(ROOT, 'src', unit)
    try:
        text = open(path, encoding='latin-1').read()
    except OSError:
        return None
    m = re.search(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+0x0*%x\b' % addr, text)
    if not m:
        return None
    nxt = re.search(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2', text[m.end():])
    body = text[m.end():m.end() + nxt.start()] if nxt else text[m.end():]
    pos = {}
    for n in names:
        sm = re.search(r'\bstatic\b[^;(){}=]*?\b%s\b' % re.escape(n), body)
        if sm:
            pos[n] = sm.start()
    return sorted(pos, key=pos.get) if len(pos) == len(names) else None


def unit_names(objpath, classes, funcs, db):
    unit = os.path.basename(objpath)[:-4]
    syms = [s for s in staticorder.obj_symbols(objpath) if s[0] == '.bss']
    subs, notes, unresolved = {}, [], []
    byfunc = {}
    for sec, off, key, name, fpart in syms:
        byfunc.setdefault(fpart, []).append((key, name))
    for fpart, items in sorted(byfunc.items()):
        toks = fpart.split('@')
        fn = toks[0]
        cls = toks[1] if len(toks) > 1 and toks[1] else ''
        ours = (cls + '::' if cls else '') + fn
        row = funcs.get(ours)
        if row is None and cls:  # an override written under the base slot's name
            row = next((v for k, v in funcs.items() if k == ours), None)
        if row is None:
            if PLACEHOLDER.match(fn):
                unresolved.append('FUNC %s (no PS2 row)' % ours)
            ps2fn = None
        else:
            addr, ps2full, band = row
            ps2fn = ps2full
            base = ps2full.split('(')[0]
            pcls, _, pfn = base.rpartition('::')
            if pfn and pfn != fn and re.match(r'^[A-Za-z_]\w*$', pfn):
                subs[fn] = pfn
                notes.append('%s -> %s [%s]' % (ours, base, band))
            if cls and pcls and pcls != cls and re.match(r'^[A-Za-z_]\w*$', pcls):
                subs[cls] = pcls
        if cls and cls not in subs:
            if cls in classes:
                subs[cls] = classes[cls][0]
            elif PLACEHOLDER.match(cls):
                unresolved.append('CLASS %s' % cls)
        named = [n for k, n in items if not n.startswith('$S')]
        if named:
            pst = ps2_statics(db, ps2fn) if ps2fn else None
            src = source_order(unit, row[0], named) if row else None
            if pst and src and len(pst) == len(src):
                for a, b in zip(src, pst):
                    if a != b:
                        subs[a] = b
            elif pst and len(named) == 1 and len(pst) == 1:
                if named[0] != pst[0]:
                    subs[named[0]] = pst[0]
            else:
                unresolved.append('STATIC %s: ours %s, PS2 %s' % (ours, ','.join(src or named), ','.join(pst) if pst else 'none'))
        # type names anywhere in the keys of this function
        for key, name in items:
            for ident in set(re.findall(r'(?<![a-z_])([cse][A-Z]\w*|[cs]Unk\w*)@', key)):
                if ident in subs or ident == cls:
                    continue
                if ident in classes:
                    subs[ident] = classes[ident][0]
                elif PLACEHOLDER.match(ident):
                    unresolved.append('TYPE %s' % ident)
    return unit, subs, notes, sorted(set(unresolved))


def main(argv):
    args = [a for a in argv if not a.startswith('--')]
    if len(args) < 2:
        print(__doc__)
        return 2
    build, outdir, want = args[0], args[1], set(args[2:])
    dbp = os.environ.get('LR2_PS2DB') or os.path.join(os.path.dirname(SHARED), 'lr2-wt', 'ps1', 'build', 'ps1', 'ps2db.json')
    if '--ps2db' in argv:
        dbp = argv[argv.index('--ps2db') + 1]
    db = json.load(open(dbp))
    classes, funcs = load_ps2_names()
    os.makedirs(outdir, exist_ok=True)
    for p in staticorder.find_objs(build):
        u = os.path.basename(p).split('.')[0]
        if want and u not in want:
            continue
        unit, subs, notes, unresolved = unit_names(p, classes, funcs, db)
        if not subs and not unresolved:
            continue
        with open(os.path.join(outdir, u + '.names'), 'w', encoding='utf-8') as f:
            f.write('# %s: candidate names from the PS2 symbol data (tools/ps2/staticnames.py)\n' % unit)
            for n in notes:
                f.write('# %s\n' % n)
            for x in unresolved:
                f.write('# UNRESOLVED %s\n' % x)
            for a, b in subs.items():
                f.write('%s=%s\n' % (a, b))
        print('%-18s %2d renames, %d unresolved%s' % (u, len(subs), len(unresolved), (': ' + '; '.join(unresolved)[:150]) if unresolved else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
