#!/usr/bin/env python3
"""Text-level unit tests for tools/duparm.py (no compiler): python tools/test_duparm.py
Each class is checked on a synthetic snippet; DUP-ARM / DUP-TAIL are also checked against fr4's two wins by
regenerating the landed text from the pre-fix text of the same commits (git show <commit>^:file)."""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import duparm

ROOT = duparm.ROOT
fails = 0


def norm(s):
    return re.sub(r'\s+', '', s)


def check(name, cond):
    global fails
    print('%-60s %s' % (name, 'ok' if cond else 'FAIL'))
    if not cond:
        fails += 1


def variants(body, classes=duparm.ALL_CLASSES, addr='0x401000'):
    src = '// FUNCTION: LEGORACERS2 %s\nint f(int a, int b) {\n%s\n}\n' % (addr, body)
    return src, duparm.variants_for(src, addr, inlines=False, classes=classes)


def apply(src, edits):
    for e in edits:
        old, new = e[-2], e[-1]
        assert src.count(old) == 1
        src = src.replace(old, new)
    return src


def has(vs, src, prefix, expect):
    return any(k.startswith(prefix) and norm(expect) in norm(apply(src, e)) for k, e in vs.items())


# (a) early-return forms
src, v = variants('int r = 0;\nif (a) { r = 1; return r; }\nr = b + 2;\nreturn r;')
check('a: aelse', has(v, src, 'aelse', 'if (a) { r = 1; return r; } else { r = b + 2; return r; }'))
check('a: aflip', has(v, src, 'aflip', 'if (!(a)) { r = b + 2; return r; } else { r = 1; return r; }'))
src, v = variants('if (a) return 3;\nb = b + 1;\nreturn b;')                       # unbraced early return
check('a: unbraced aelse', has(v, src, 'aelse', 'if (a) { return 3; } else { b = b + 1; return b; }'))
# (b) tail after an else-less if
src, v = variants('if (a) b++;\nb += 2;\nreturn b;')
check('b: unbraced arm btail', has(v, src, 'btail', 'if (a) { b++; b += 2; return b; } b += 2; return b;'))
src, v = variants('while (a) {\nif (b) a--;\nb += 2;\n}\nreturn a;')
check('b: inner-block tail', has(v, src, 'btail', 'if (b) { a--; b += 2; } b += 2;'))
# (c) loop test at top and bottom
src, v = variants('while (a < b) {\na += 2;\n}\nreturn a;')
check('c: while -> if + do/while', has(v, src, 'while', 'if (a < b) { do { a += 2; } while (a < b); }'))
src, v = variants('int i;\nfor (i = 0; i < b; i++) {\na += i;\n}\nreturn a;')
check('c: for -> init; if + do/while', has(v, src, 'for', 'i = 0; if (i < b) { do { a += i; i++; } while (i < b); }'))
src, v = variants('int i;\nfor (i = 0; i < b; i++) {\nif (a) continue;\na += i;\n}\nreturn a;')
check('c: for with continue skipped', not any(k.startswith('for') for k in v))
# (d) switch arms sharing a tail
src, v = variants('switch (a) {\ncase 1: b = 1; break;\ncase 2: b = 2; break;\ndefault: b = 3; break;\n}\nreturn b;')
check('d: swtail', has(v, src, 'swtail', 'case 1: b = 1; { return b; } case 2: b = 2; { return b; }'))
src, v = variants('switch (a) {\ncase 1: b = 1; b++; break;\ncase 2: b = 2; b++; break;\ndefault: b = 3; b++; break;\n}\nreturn b;')
check('d: swundup', has(v, src, 'swundup', 'case 1: b = 1; break; case 2: b = 2; break; default: b = 3; break; } b++;'))
# (e) long tails
long_tail = ''.join('b += %d;\n' % i for i in range(9)) + 'return b;'
src, v = variants('if (a) { b = 1; } else { b = 2; }\n' + long_tail, classes=('tail',))
check('e: 9-statement tail not generated without e', not any(k.startswith('tail') and 'p' not in k for k in v))
src, v = variants('if (a) { b = 1; } else { b = 2; }\n' + long_tail, classes=('tail', 'e'))
check('e: 9-statement tail generated with e', any(k.startswith('tail') for k in v))
src, v = variants('if (a) { b = 1; } else { b = 2; }\nif (b) { b++; }\nreturn b;', classes=('tail', 'e'))
check('e: braces in tail', has(v, src, 'tail', 'if (a) { b = 1; if (b) { b++; } return b; }'))
# classes selector
src, v = variants('if (a) { b = 1; } else { b = 2; }\nreturn b;', classes=('undup',))
check('selector: only undup', all(k.startswith('undup') for k in v))
# (f) two levels of inlines: outer inline called from the function, inner inline called from the outer one
cache = duparm.header_inlines.__defaults__[0]
cache.clear()
for name, s in (('outer', 'int outer(int a) { if (a) { return inner(a); } return 0; }'),
                ('inner', 'int inner(int a) { if (a > 1) { a++; } else { a--; } return a; }')):
    b0 = s.index('{')
    cache[name] = ('x.h', s, b0, duparm.match_close(s, b0, '{', '}'))
cache[''] = None
src2 = '// FUNCTION: LEGORACERS2 0x401000\nint f(int a, int b) {\nreturn outer(a);\n}\n'
v = duparm.variants_for(src2, '0x401000', inlines=True)
check('f: h2_outer_inner variants', any(k.startswith('h2_outer_inner_') for k in v))
check('f: not generated without f', not any(k.startswith('h2_') for k in
                                           duparm.variants_for(src2, '0x401000', classes=('tail',))))
cache.clear()


# fr4's wins: the landed text must be one of the variants generated from the pre-fix text
def git_show(rev, path):
    r = subprocess.run(['git', 'show', '%s:%s' % (rev, path)], cwd=ROOT, capture_output=True, text=True)
    return r.stdout.replace('\r\n', '\n') if r.returncode == 0 else None


def regen(commit, path, addr, prefix, needle, inline=None):
    pre = git_show(commit + '^', path)
    post = git_show(commit, path)
    if pre is None or post is None:
        print('(skip: %s not in this clone)' % commit)
        return
    if inline:
        m = re.search(r'\b%s\s*\(' % inline, pre)
        b0 = pre.index('{', m.end())
        vs = duparm.gen(pre, b0 + 1, duparm.match_close(pre, b0, '{', '}'))
    else:
        vs = duparm.variants_for(pre, addr, inlines=False)
    assert norm(needle) in norm(post)       # the landed text has the needle; a variant of the pre-fix text must too
    hit = [k for k, e in vs.items() if k.startswith(prefix) and norm(needle) in norm(apply(pre, e))]
    check('fr4 %s %s regenerated %s' % (path, addr, hit[:2]), bool(hit))


regen('428f71cf', 'src/terrainquery.cpp', '0x4c46e0', 'and', 'if (prevTile != 0) { if (x >= prevTile->m_originX')
regen('b859804e', 'src/sclist32.h', '0x507910', 'tail',
      'm_entries[0].m_next = next; m_entries[m_count].m_value = p_key; m_count++; return 1; } else {', inline='FUN_inline_Insert')
print('FAILED' if fails else 'all ok')
sys.exit(1 if fails else 0)
