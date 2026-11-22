#!/usr/bin/env python
"""refprobe.py - which SOURCE construct adds / removes a COUNTED reference in c2's global colouring? (cx17)

usage:
  python tools/refprobe.py                     # every family, table on stdout
  python tools/refprobe.py --fam inc,test0     # some families
  python tools/refprobe.py --raw NAME          # raw reference list of one probe function (line, block, cost, IL)
  python tools/refprobe.py --list              # families and forms
  python tools/refprobe.py --tsv F             # also write the machine-readable rows (not read by any tool yet)

One compile of a generated standalone file (build/refprobe/probe.cpp, all probe functions in it, nobody calls them)
under the regwhatif logger (unmodified cl.exe / c2.dll + breakpoint logger). Every probe function is the same BASE
with one statement FORM dropped into a slot at loop depth 0, 1 or 2:

    int f(S* p_s, int p_n) { int x = src(1); int y = src(2); <D0>
        for (int i = 0; i < p_n; i++) { sink(i); <D1>
            for (int j = 0; j < p_s->m_c; j++) { sink(j); <D2> } }
        sink(y); sink(x); return p_n; }

Per function the tool reads what FUN_10724b25 counted: per range the references (+0x24), the per-block cost, the
priority (+0x0c) and benefit (+0x3c), and each counted reference with its source line and IL text. The table gives,
per form and depth, the counted references ON THE FORM'S LINES per variable (uses + defs, cost), the change in
total references / benefit / priority of each candidate against the empty-slot base, and the change in the number
of blocks and in N_b of the slot's block. Everything printed is measured; nothing is modelled here.
"""
import argparse
import os
import re
import shutil
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import regwhatif as rw       # noqa: E402
import tiepredict as tp      # noqa: E402
import reglog as rl          # noqa: E402

HEAD = '''struct S { int m_a; int m_b; int m_c; int m_d; int m_arr[8]; char m_ch; short m_sh; unsigned char m_uc;
    void Meth(int); int Get(); };
extern int src(int);
extern void sink(int);
extern void sinkp(int*);
extern void sinkr(int&);
extern void sinkf(float);
extern void sinkc(char);
extern void sinks(short);
extern void sinkS(S*);
extern int g_tab[16];
extern int g_v;
extern S g_s;
'''

VARS = ('x', 'y', 'p_s', 'p_n', 'i', 'j')

# family -> [(form name, statement text (may hold \n), extra declarations placed after `int y`)]
FAM = {}


def fam(name, *forms):
    FAM[name] = [(f[0], f[1], f[2] if len(f) > 2 else '') for f in forms]


fam('use', ('sink(x)', 'sink(x);'), ('sink(x+1)', 'sink(x + 1);'), ('g=x', 'g_v = x;'), ('m=x', 'p_s->m_b = x;'),
    ('sink(x);sink(x)', 'sink(x);\nsink(x);'), ('sink(x+x)', 'sink(x + x);'), ('sink(x*x)', 'sink(x * x);'))
fam('inc', ('x=x+1', 'x = x + 1;'), ('x++', 'x++;'), ('++x', '++x;'), ('x+=1', 'x += 1;'), ('x+=2', 'x += 2;'),
    ('x=x+y', 'x = x + y;'), ('x+=y', 'x += y;'), ('x=y+x', 'x = y + x;'), ('x=-x', 'x = -x;'),
    ('x=x*3', 'x = x * 3;'), ('x<<=1', 'x <<= 1;'), ('x=src()', 'x = src(3);'), ('x=m', 'x = p_s->m_b;'),
    ('x=0', 'x = 0;'), ('x=y', 'x = y;'))
fam('test', ('if(x)', 'if (x)\nsink(7);'), ('if(x!=0)', 'if (x != 0)\nsink(7);'),
    ('if(!x)', 'if (!x)\nsink(7);'), ('if(x==0)', 'if (x == 0)\nsink(7);'),
    ('if(x>0)', 'if (x > 0)\nsink(7);'), ('if(x==5)', 'if (x == 5)\nsink(7);'),
    ('if(x==y)', 'if (x == y)\nsink(7);'), ('if(x<y)', 'if (x < y)\nsink(7);'),
    ('if(x==m)', 'if (x == p_s->m_b)\nsink(7);'), ('if(x&4)', 'if (x & 4)\nsink(7);'),
    ('if(x)else', 'if (x)\nsink(7);\nelse\nsink(8);'), ('if(!x)else', 'if (!x)\nsink(8);\nelse\nsink(7);'))
fam('tern', ('if/else call', 'if (x)\nsink(7);\nelse\nsink(8);'), ('sink(x?7:8)', 'sink(x ? 7 : 8);'),
    ('if/else store', 'if (x)\ng_v = 7;\nelse\ng_v = 8;'), ('g=x?7:8', 'g_v = x ? 7 : 8;'),
    ('g=x?y:8', 'g_v = x ? y : 8;'), ('if(x)g=y;else g=8', 'if (x)\ng_v = y;\nelse\ng_v = 8;'),
    ('g=x?x:8', 'g_v = x ? x : 8;'), ('g=(x!=0)', 'g_v = (x != 0);'), ('g=x?1:0', 'g_v = x ? 1 : 0;'),
    ('g=tab[x?1:2]', 'g_v = g_tab[x ? 1 : 2];'), ('t=x?..;sink(t)', 'int t = x ? 7 : 8;\nsink(t);'))
fam('logic', ('if(x&&y)', 'if (x && y)\nsink(7);'), ('if(x)if(y)', 'if (x)\nif (y)\nsink(7);'),
    ('if(x||y)', 'if (x || y)\nsink(7);'), ('if(x|y)', 'if (x | y)\nsink(7);'),
    ('if(x&&x>y)', 'if (x && x > y)\nsink(7);'), ('if(x&&m)', 'if (x && p_s->m_b)\nsink(7);'),
    ('if(!(x&&y))', 'if (!(x && y))\nsink(7);'), ('g=x&&y', 'g_v = x && y;'))
fam('arg', ('sink(x)', 'sink(x);'), ('sinkp(&x)', 'sinkp(&x);'), ('sinkr(x)', 'sinkr(x);'),
    ('p_s->Meth(x)', 'p_s->Meth(x);'), ('p_s->Meth(1)', 'p_s->Meth(1);'), ('sinkS(p_s)', 'sinkS(p_s);'),
    ('g_s.Meth(x)', 'g_s.Meth(x);'), ('sink(p_s->Get())', 'sink(p_s->Get());'),
    ('sink(x) x2 args', 'sink(src(x));'), ('sink(p_n)', 'sink(p_n);'))
fam('addr', ('sink(tab[x])', 'sink(g_tab[x]);'), ('sink(*(tab+x))', 'sink(*(g_tab + x));'),
    ('sinkp(&tab[x])', 'sinkp(&g_tab[x]);'), ('sinkp(tab+x)', 'sinkp(g_tab + x);'),
    ('sink(m_arr[x])', 'sink(p_s->m_arr[x]);'), ('sinkp(&m_arr[x])', 'sinkp(&p_s->m_arr[x]);'),
    ('sinkp(&p_s->m_b)', 'sinkp(&p_s->m_b);'), ('sink(p_s->m_b)', 'sink(p_s->m_b);'),
    ('tab[x]=y', 'g_tab[x] = y;'), ('tab[x]=0', 'g_tab[x] = 0;'), ('tab[x]++', 'g_tab[x]++;'))
fam('cast', ('sink(x)', 'sink(x);'), ('sinkc((char)x)', 'sinkc((char)x);'), ('sinks((short)x)', 'sinks((short)x);'),
    ('sink((unsigned)x)', 'sink((unsigned)x);'), ('sinkf((float)x)', 'sinkf((float)x);'),
    ('sink((char)x)', 'sink((char)x);'), ('sink((unsigned char)x)', 'sink((unsigned char)x);'),
    ('sink(x&0xff)', 'sink(x & 0xff);'), ('m_ch=(char)x', 'p_s->m_ch = (char)x;'), ('m_sh=(short)x', 'p_s->m_sh = (short)x;'),
    ('x=m_ch', 'x = p_s->m_ch;'), ('x=m_uc', 'x = p_s->m_uc;'), ('x=m_sh', 'x = p_s->m_sh;'))
fam('copy', ('sink(x)', 'sink(x);'), ('t=x;sink(t)', 'int t = x;\nsink(t);'),
    ('t=x;sink(t);sink(t)', 'int t = x;\nsink(t);\nsink(t);'), ('sink(x);sink(x)', 'sink(x);\nsink(x);'),
    ('t=x dead', 'int t = x;'), ('t=x;t=5;sink(t)', 'int t = x;\nt = 5;\nsink(t);'),
    ('z=x (z decl top)', 'z = x;\nsink(z);', 'int z;'), ('z=x init top', 'sink(z);', 'int z = x;'),
    ('t=x+1;sink(t);sink(t)', 'int t = x + 1;\nsink(t);\nsink(t);'), ('sink(x+1);sink(x+1)', 'sink(x + 1);\nsink(x + 1);'))
fam('member', ('sink(m);sink(m)', 'sink(p_s->m_b);\nsink(p_s->m_b);'),
    ('t=m;sink(t);sink(t)', 'int t = p_s->m_b;\nsink(t);\nsink(t);'),
    ('sink(m+1);g=m', 'sink(p_s->m_b + 1);\ng_v = p_s->m_b;'), ('t=m;sink(t+1);g=t', 'int t = p_s->m_b;\nsink(t + 1);\ng_v = t;'),
    ('m=1;m_d=2', 'p_s->m_b = 1;\np_s->m_d = 2;'), ('q=p_s;q->..', 'S* q = p_s;\nq->m_b = 1;\nq->m_d = 2;'),
    ('sink(p_n);sink(p_n)', 'sink(p_n);\nsink(p_n);'), ('t=p_n;sink(t);sink(t)', 'int t = p_n;\nsink(t);\nsink(t);'),
    ('g=m_b+m_d', 'g_v = p_s->m_b + p_s->m_d;'), ('a=m_b;b=m_d;g=a+b', 'int a = p_s->m_b;\nint b = p_s->m_d;\ng_v = a + b;'))
fam('cse', ('g=x+y;m=x+y', 'g_v = x + y;\np_s->m_b = x + y;'), ('t=x+y;g=t;m=t', 'int t = x + y;\ng_v = t;\np_s->m_b = t;'),
    ('sink(x+y);sink(x+y)', 'sink(x + y);\nsink(x + y);'), ('g=x*4;m=x*4', 'g_v = x * 4;\np_s->m_b = x * 4;'),
    ('g=tab[x];m=tab[x]', 'g_v = g_tab[x];\np_s->m_b = g_tab[x];'), ('g=x;m=x', 'g_v = x;\np_s->m_b = x;'),
    ('g=m=x', 'g_v = p_s->m_b = x;'), ('g=x+y', 'g_v = x + y;'))
fam('dead', ('none', ';'), ('if(0)sink(x)', 'if (0)\nsink(x);'), ('x=x', 'x = x;'), ('x+0', 'g_v = x + 0;'),
    ('x*1', 'g_v = x * 1;'), ('t=x*0', 'g_v = x * 0;'), ('(void)x', '(void)x;'), ('k=5;sink(x+k)', 'int k = 5;\nsink(x + k);'),
    ('sink(x+5)', 'sink(x + 5);'), ('x-x', 'g_v = x - x;'), ('g=x', 'g_v = x;'), ('x&&0', 'if (x && 0)\nsink(7);'),
    ('t=x+1 dead', 'int t = x + 1;'), ('x^=0', 'x ^= 0;'))
fam('ret', ('none', ';'), ('early ret x', 'if (g_v)\nreturn x;'), ('early ret 0', 'if (g_v)\nreturn 0;'),
    ('early ret y', 'if (g_v)\nreturn y;'), ('early ret x+1', 'if (g_v)\nreturn x + 1;'))
fam('ptr', ('for k tab[k]', 'for (int k = 0; k < 8; k++)\nsink(p_s->m_arr[k]);'),
    ('for q++', 'for (int* q = p_s->m_arr; q < p_s->m_arr + 8; q++)\nsink(*q);'),
    ('k; q walk', 'int* q = p_s->m_arr;\nfor (int k = 0; k < 8; k++)\nsink(*q++);'),
    ('for k<x tab[k]', 'for (int k = 0; k < x; k++)\nsink(g_tab[k]);'),
    ('for k tab[k] body x', 'for (int k = 0; k < 8; k++)\nsink(g_tab[k] + x);'),
    ('while(x--)', 'while (x--)\nsink(7);'), ('while(x) x--', 'while (x) {\nsink(7);\nx--;\n}'),
    ('do while(--x)', 'do {\nsink(7);\n} while (--x);'), ('for(;x;x--)', 'for (; x; x--)\nsink(7);'),
    ('for(;x>0;x--)', 'for (; x > 0; x--)\nsink(7);'), ('for(;x!=0;--x)', 'for (; x != 0; --x)\nsink(7);'))
fam('init', ('none', ';'), ('w=0 top; w=src here', 'w = src(9);\nsink(w);', 'int w = 0;'),
    ('w top; w=src here', 'w = src(9);\nsink(w);', 'int w;'), ('int w=src here', 'int w = src(9);\nsink(w);'),
    ('w=x top; use here', 'sink(w);', 'int w = x;'), ('w=x+1 top; use here', 'sink(w);', 'int w = x + 1;'),
    ('int w=x+1 here', 'int w = x + 1;\nsink(w);'), ('w=5 top; use here', 'sink(w);', 'int w = 5;'))


def gen():
    """-> (text, funcs) ; funcs[name] = dict(fam, form, depth, slot=(first line, last line), marks={var: line})"""
    out = HEAD.split('\n')
    funcs = {}

    def emit(name, stmt, decl, depth, famname, form):
        L = out.append
        info = dict(fam=famname, form=form, depth=depth, marks={})
        L('int %s(S* p_s, int p_n)' % name)
        L('{')
        info['brace'] = len(out)
        L('int x = src(1);')
        info['marks']['x'] = len(out)
        L('int y = src(2);')
        info['marks']['y'] = len(out)
        if decl:
            L(decl)
        s0 = s1 = 0
        if depth == 0 and stmt:
            s0 = len(out) + 1
            out.extend(stmt.split('\n'))
            s1 = len(out)
        L('for (int i = 0; i < p_n; i++) {')
        L('sink(i);')
        info['marks']['i'] = len(out)
        if depth == 1 and stmt:
            s0 = len(out) + 1
            out.extend(stmt.split('\n'))
            s1 = len(out)
        L('for (int j = 0; j < p_s->m_c; j++) {')
        L('sink(j);')
        info['marks']['j'] = len(out)
        if depth == 2 and stmt:
            s0 = len(out) + 1
            out.extend(stmt.split('\n'))
            s1 = len(out)
        L('}')
        L('}')
        L('sink(y);')
        L('sink(x);')
        L('return p_n;')
        info['marks']['p_n'] = len(out)
        L('}')
        info['slot'] = (s0, s1)
        funcs[name] = info

    emit('f_base', '', '', -1, 'base', 'base')
    emit('f_base2', '', '', -1, 'base', 'base2')
    n = 0
    for fname, forms in FAM.items():
        for form, stmt, decl in forms:
            n += 1
            for d in (0, 1, 2):
                emit('f%03d_d%d' % (n, d), stmt, decl, d, fname, form)
    return '\n'.join(out) + '\n', funcs


def split_log(tmp):
    """one log per probe function (the whole log is ~50 MB; parsing it once per function is far too slow)"""
    d = os.path.join(tmp, 'fn')
    if os.path.isdir(d):
        return d
    os.makedirs(d)
    out = None
    tag = 'BP %x ' % tp.FN_START
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        if line.startswith(tag):
            parts = line.rstrip().split(' |')
            ds = [tp.words(q.partition(':')[2]) for q in parts[1:]]
            m = re.match(r'\?(\w+)@@', tp.dstr(ds[0]) if ds else '')
            if out:
                out.close()
                out = None
            if m:
                sub = os.path.join(d, m.group(1))
                os.makedirs(sub, exist_ok=True)
                out = open(os.path.join(sub, 'log.txt'), 'a', encoding='latin-1')
        if out:
            out.write(line)
    if out:
        out.close()
    return d


def measure(tmp, name, info, il=None):
    tmp = os.path.join(split_log(tmp), name)
    if not os.path.isdir(tmp):
        return None
    log = rw.parse_log(tmp, re.compile(r'^\?%s@@' % name))
    if not log['rounds']:
        return None
    rnd = log['rounds'][0]
    il = {}
    try:
        for fn in rl.parse(tmp, (name, None)):
            for e in fn['events']:
                if e['t'] == 'ins':
                    il[e['ptr']] = rl.ins_text(e)
    except Exception as ex:          # IL text is a convenience only
        il = {}
    off = info['brace'] - 1          # the log's lines count from the function's opening brace (= 1)
    marks = {v: ln - off for v, ln in info['marks'].items()}
    slot = tuple(ln - off if ln else 0 for ln in info['slot'])
    ins = {}
    for e in log['events']:
        if e[0] == 'round' and e[1] > 0:
            break
        if e[0] == 'ins' and e[1] not in ins:
            ins[e[1]] = e[2]
    blocks = rnd['blocks']
    res = dict(nrounds=len(log['rounds']), nblocks=len(blocks), ranges={}, slot=[], blocks=blocks, var={})
    keyvar = {}
    SYM = {'k4#3': 'x', 'k4#4': 'y', 'k5#1': 'p_n', 'k5#2': 'p_s'}     # symbol ids are stable: declaration order
    for k, refs in rnd['refs'].items():
        d = ins.get(k, {}).get('desc', '?')
        if d in SYM:
            keyvar[k] = SYM[d]
            continue
        for r in refs:
            for v in ('i', 'j'):
                if r['line'] == marks[v] and r['cost']:
                    keyvar.setdefault(k, v)
    for k, refs in rnd['refs'].items():
        d = ins.get(k, {}).get('desc', '?')
        nm = keyvar.get(k)
        if nm is None:
            nm = d
        tot = len(refs)
        cost = sum(r['cost'] for r in refs)
        row = dict(desc=d, refs=tot, cost=cost, pri=ins.get(k, {}).get('pri'), ben=ins.get(k, {}).get('ben'),
                   listed=k in ins, perblock=defaultdict(int))
        for r in refs:
            row['perblock'][r['bi']] += r['cost']
        if nm in res['ranges']:
            nm = nm + "'"
        res['ranges'][nm] = row
        s0, s1 = slot
        for r in refs:
            if s0 and s0 <= r['line'] <= s1:
                res['slot'].append((nm, r['kind'], r['cost'], r['bi'], r['line'] - s0, il.get(r['ptr'], '?')))
    res['thru'] = {}
    for k, ts in rnd['terms'].items():
        nm = keyvar.get(k) or ins.get(k, {}).get('desc', '?')
        res['thru'][nm] = sum(1 for t in ts if t[1] == 't')
    # block of the slot marker (statement just before the slot)
    return res


def fmt_slot(res):
    c = defaultdict(lambda: [0, 0, 0])
    for nm, kind, cost, bi, ln, txt in res['slot']:
        c[nm][0 if kind == 'use' else 1] += 1
        c[nm][2] += cost
    return ' '.join('%s:%du+%dd(c%d)' % (nm, v[0], v[1], v[2]) for nm, v in sorted(c.items())) or '-'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fam')
    ap.add_argument('--raw')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--tsv')
    ap.add_argument('--tmp', help='reuse a finished compile directory')
    a = ap.parse_args()
    if a.fam:
        keep = a.fam.split(',')
        for k in list(FAM):
            if k not in keep:
                del FAM[k]
    if a.list:
        for k, v in FAM.items():
            print(k, ':', ' | '.join(f[0] for f in v))
        return
    text, funcs = gen()
    base = os.path.join(tp.ROOT, 'build', 'refprobe')
    os.makedirs(base, exist_ok=True)
    src = os.path.join(base, 'probe.cpp')
    if a.tmp:
        tmp = a.tmp
    else:
        open(src, 'w', newline='\n').write(text)
        tmp = rw.compile_unit(src, tag='rp')
        print('# compile dir: %s' % tmp)
    il = None
    if a.raw:
        info = funcs[a.raw]
        res = measure(tmp, a.raw, info, il)
        print('# %s %s / %s depth %d; blocks (id, depth, w, N_b): %s' % (a.raw, info['fam'], info['form'], info['depth'],
                                                                      res['blocks']))
        for nm, r in sorted(res['ranges'].items()):
            print('  %-8s %-8s refs %2d cost %2d pri %s ben %s thru %s perblock %s' % (
                nm, r['desc'], r['refs'], r['cost'], r['pri'], r['ben'], res['thru'].get(nm), dict(r['perblock'])))
        for s in res['slot']:
            print('  slot: %s' % (s,))
        return
    b = measure(tmp, 'f_base', funcs['f_base'], il)
    b2 = measure(tmp, 'f_base2', funcs['f_base2'], il)
    same = all(b['ranges'].get(v, {}).get('pri') == b2['ranges'].get(v, {}).get('pri') and
               b['ranges'].get(v, {}).get('refs') == b2['ranges'].get(v, {}).get('refs') for v in VARS)
    print('# base: blocks %d; %s; control (same body, second name) identical: %s' % (
        b['nblocks'], ' '.join('%s refs %s pri %s ben %s thru %s' % (v, b['ranges'].get(v, {}).get('refs'),
                                                                     b['ranges'].get(v, {}).get('pri'),
                                                                     b['ranges'].get(v, {}).get('ben'),
                                                                     b['thru'].get(v)) for v in VARS), same))
    print('# base blocks (id, depth, w, N_b): %s' % b['blocks'])
    rows = []
    last = None
    for name, info in funcs.items():
        if info['fam'] == 'base':
            continue
        res = measure(tmp, name, info, il)
        if info['fam'] != last:
            print('\n## %s' % info['fam'])
            print('form | depth | counted refs on the form\'s lines | d refs x,y,p_s,p_n,i,j | d benefit | d priority | '
                  'd blocks | other ranges | rounds')
            last = info['fam']
        if res is None:
            print('%s | %d | NO DATA' % (info['form'], info['depth']))
            continue

        def dl(f):
            out = []
            for v in VARS:
                p, q = res['ranges'].get(v, {}).get(f), b['ranges'].get(v, {}).get(f)
                out.append('?' if p is None or q is None else '%+d' % (p - q))
            return ','.join(out)
        oth = ' '.join('%s[r%d p%s]' % (nm, r['refs'], r['pri']) for nm, r in sorted(res['ranges'].items())
                       if nm not in VARS and r['listed'])
        print('%s | %d | %s | %s | %s | %s | %+d | %s | %d' % (
            info['form'], info['depth'], fmt_slot(res), dl('refs'), dl('ben'), dl('pri'),
            res['nblocks'] - b['nblocks'], oth or '-', res['nrounds']))
        rows.append((info['fam'], info['form'], info['depth'], fmt_slot(res), dl('refs'), dl('ben'), dl('pri'),
                     res['nblocks'] - b['nblocks'], oth or '-'))
    if a.tsv:
        with open(a.tsv, 'w', newline='\n') as f:
            f.write('family\tform\tdepth\tslot_refs\td_refs(%s)\td_ben\td_pri\td_blocks\tother\n' % ','.join(VARS))
            for r in rows:
                f.write('\t'.join(str(x) for x in r) + '\n')
    if not a.tmp and not os.environ.get('REFPROBE_KEEP'):
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()
