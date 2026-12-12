"""Per-function locals / parameters / lexical blocks from the PS2 DWARF v1 .debug (worker ps2x1).

  python tools/ps2/locals.py                 # coverage: functions with DWARF, locals, blocks
  python tools/ps2/locals.py --fn NAME       # one function (substring of name or mangled name)
  python tools/ps2/locals.py --all           # every game function

Prints, per function: parameters, then locals in DECLARATION order (DIE order = source order in
Metrowerks), each with its lexical block (nesting depth and the block's PS2 pc range) and location
(reg N / sp+N). Use it for deep10's register levers: a named local declared inside a block, and
declaration order of locals.

Coverage is tiny: MW emitted .debug only for Overlay\\Font.cpp and Overlay\\Loading Screens.cpp
(plus crt0 / gcc_wrapper stubs), so 19 game functions, 14 PC counterparts. Every other game file was
built without -g. Reads the user's disc file from outside the repo; prints derived facts only.
"""
import argparse, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dwarf1

AT_LOWPC, AT_HIGHPC = dwarf1.AT_LOWPC, dwarf1.AT_HIGHPC


def scopes(dw, d, depth=0, block=None, out=None):
    out = [] if out is None else out
    for k in d.kids:
        if k.tag in (0x05, 0x0c):
            out.append(dict(kind='param' if k.tag == 0x05 else 'local', name=k.name,
                            type=dw.type_of(k.at)[0], loc=dw.loc(k.at.get(dwarf1.AT_LOCATION, b''))[0],
                            depth=depth, block=block))
        elif k.tag == 0x0b:
            b = (k.at.get(AT_LOWPC), k.at.get(AT_HIGHPC))
            out.append(dict(kind='block', name=None, type='', loc='', depth=depth + 1, block=b))
            scopes(dw, k, depth + 1, b, out)
    return out


def game_funcs(dw):
    for d in dw.order:
        if d.tag == 0x06 and d.cu is not None and d.cu.name and 'Lego Racers 2' in d.cu.name:
            yield d


def show(dw, d):
    lo, hi = d.at.get(AT_LOWPC), d.at.get(AT_HIGHPC)
    print('== %s  [%s]  ps2 %#x-%#x  cu=%s' % (d.name, d.at.get(dwarf1.MW_MANGLED), lo or 0, hi or 0,
                                              os.path.basename(d.cu.name.replace('\\', '/'))))
    for e in scopes(dw, d):
        ind = '  ' * e['depth']
        if e['kind'] == 'block':
            print('  %s{ block %#x-%#x' % (ind[:-2], e['block'][0] or 0, e['block'][1] or 0))
        else:
            print('  %s%-5s %-28s %-24s %s' % (ind, e['kind'], e['type'], e['name'], e['loc']))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fn')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    dw = dwarf1.Dwarf()
    fs = list(game_funcs(dw))
    if a.fn:
        for d in fs:
            if a.fn in (d.name or '') or a.fn in (d.at.get(dwarf1.MW_MANGLED) or ''):
                show(dw, d)
        return
    if a.all:
        for d in fs:
            show(dw, d)
        return
    nl = nb = np_ = 0
    for d in fs:
        s = scopes(dw, d)
        nl += sum(e['kind'] == 'local' for e in s)
        nb += sum(e['kind'] == 'block' for e in s)
        np_ += sum(e['kind'] == 'param' for e in s)
    print('game functions with DWARF: %d; params %d, locals %d, blocks %d' % (len(fs), np_, nl, nb))
    print('CUs:', sorted({os.path.basename(d.cu.name.replace('\\', '/')) for d in fs}))


if __name__ == '__main__':
    main()
