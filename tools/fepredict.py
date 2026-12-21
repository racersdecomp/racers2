"""fepredict.py - the VC6 front-end (c1xx) model as a predictor: which SOURCE change gives which IL change
(fe1, 2026-11-28). Write-up and evidence: notes/workers/fe1.md (rules FE-K* = keys/numbering, FE-O* = emission order
and shape). Instrument: tools/feprobe.py (probe source -> compact IL, front end only, ~1.5 s).

  python tools/fepredict.py rules                         the model, one line per rule
  python tools/fepredict.py explain "<ilsolve human text>"   predicted source form(s) and IL side effects per edit
  python tools/fepredict.py rows [notes/il_targets.md]     the prediction for every row of the IL target table
  python tools/fepredict.py gens 0xADDR "<human>" [--src FILE]   the source variants the generators below make
  python tools/fepredict.py measure UNIT.cpp 0xADDR --variant SPEC.py [--name N]   front-end-only: what a source
          edit (fscore --variant spec) changes in the function's IL (ildiff.explain) and in its keys

For ilmap (il1): GENS_FE = [(kind, g(lines, span, h) -> [(desc, new_lines)])] in ilmap's generator format, covering
the ilsolve kinds ilmap has no generator for (unname, armswap, elsewrap, elseunwrap, chain, unchain, for2while,
while2for). ilmap.gen_for() appends them when this module imports (one guarded import in ilmap).
"""
import os
import re
import sys
import lr2paths

CRLF, LF = chr(13) + chr(10), chr(10)
TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
sys.path.insert(0, TOOLDIR)

# ------------------------------------------------------------------------------------------------ the model
RULES = [
    ('FE-K1', 'one key counter per unit; a function\'s PARAMETERS are numbered in declaration order when its '
              'declarator is parsed (before the function\'s own key for a first declaration; a member declared in '
              'its class keeps the class-time key, the body\'s keys come much later)'),
    ('FE-K2', 'body keys in PARSE order: the return label first (fn body start), then locals at their declaration, '
              'temporaries and labels where their construct is parsed; nothing is reused across statements or scopes'),
    ('FE-K3', 'explicit temporaries (`T(..)`, by-value return into a temp) get keys left to right at parse; implicit '
              'conversion temporaries (`"..."` -> const T&) get theirs only when the call is bound, i.e. after every '
              'explicit temporary of the same argument list (takeNN("a", N("b")): N("b") k+2, "a" k+3)'),
    ('FE-K4', 'labels: if 1, if/else 2, for 3 (cond, continue, break), while 3 (one unused, no record), do 3, '
              'switch 1 + 1 per case + break; && / || one label per operator, outer construct numbered first'),
    ('FE-K5', 'sy record order is NOT key order (labels newest first, an unused local after the used one); c2 '
              'ignores record order (G63)'),
    ('FE-K6', 'a source-placed local shifts every later key of the unit by +1; ilsolve gives it a fresh key at the '
              'end instead. Measured (tools/ilrekey.py, 3 targets x 5 positions): the score does not move, so '
              'canonical-IL distance 0 is enough for name/callname/copy mappings'),
    ('FE-O1', 'call arguments are emitted RIGHT to left (push order), each fully (its temporaries first); the callee '
              'symbol and `this` come before the arguments'),
    ('FE-O2', 'inline functions stay CALLS in the IL (c2 inlines, /Ob is a c2 decision): accessor vs direct field '
              'access are different IL that c2 may turn into the same code'),
    ('FE-O3', 'no logical folding: `!(a<b)` = compare + jump-if-true, `a>=b` = inverse compare + jump-if-false, '
              '`x` / `x!=0` / `!x` / `x==0` are four different IL forms (also for floats)'),
    ('FE-O4', '`if (a && b)` = two jump-if-false to ONE label; nested `if (a) { if (b) }` = two labels'),
    ('FE-O5', '`for (int i = 0; ..)` emits an extra dead `i;` load statement after the init; `int i; for (i = 0; ..)` '
              'does not. for = init; jump cond; L_inc: inc; L_cond: test; body; jump L_inc; while = L_top: test; '
              'body; jump L_top'),
    ('FE-O6', '`if (c) return; else { B }` keeps a dead jump + label after the return; `if (c) return; B` does not'),
    ('FE-O7', '`a = b = c` is ONE statement with nested assigns; two stores are two statements'),
    ('FE-O8', 'compound `x += k` = op-assign node; `x = x + k` = load/add/assign; `x++` statement = post-inc node; '
              '`++x` and `x += 1` give the same IL'),
    ('FE-O9', 'constants carry a context flag in the type byte (0xa6 in an arithmetic operand, 0x86 as a converted / '
              'assigned value); `f * 2.0` converts f to double, `f * 2` folds 2 to a float constant'),
    ('FE-O10', 'struct init `V c = f()` builds in place (hidden return pointer = &c); `c = f()` and `*out = f()` go '
               'through a temporary and a block copy; by-value struct arguments are copied without a temporary'),
    ('FE-O11', '`?:` stays one expression (no labels: c2 builds the branches); comma = one op node'),
    ('FE-O12', 'local declaration order = key order and statement order only; swapping two independent initialised '
               'declarations swaps two statements (the ilsolve declinit kind)'),
]

# ilsolve edit kind -> (source form, rules, predicted IL side effects / caveats)
PREDICT = {
    'name': ('`T tmp = <value>;` right before the statement, the occurrence replaced by tmp (T = declared type)',
             'FE-K2 FE-K6', 'one local record, one assign statement; later keys +1 (score-neutral, FE-K6). If the value '
             'is read through an inline accessor in the target, use the accessor (FE-O2)'),
    'callname': ('`T r = f(..);` before the statement', 'FE-K2 FE-O1',
                 'the call leaves the statement: its arguments are evaluated before the rest of the statement'),
    'copy': ('`T c = v;` after v\'s definition, later reads of v read c', 'FE-K2', 'one record, one assign'),
    'paramcopy': ('`T p = p_x;` at entry, the body reads p', 'FE-K2', 'one record at the top'),
    'dupread': ('a use of the local replaced by its initialiser text', 'FE-O2', 'the local may become single-use'),
    'reuse': ('the repeated expression replaced by the local that already holds it', '', ''),
    'merge': ('the second local\'s declaration becomes an assignment to the first (one variable for both)', 'FE-K2',
              'one record fewer; keys after it -1'),
    'split': ('the redefinition becomes a new declaration `T v2 = ..;` and later uses read v2', 'FE-K2', ''),
    'unname': ('the local\'s declaration deleted, its initialiser written at its one use (parenthesised)', 'FE-K2',
               'one record fewer'),
    'movestmt': ('the statement moved by n statements (or n-1 / n+1 when blank/compound statements intervene)', '', ''),
    'swapstmt': ('the two statements exchanged', '', ''),
    'movexblk': ('the statement moved across the block boundary', 'FE-K2', 'a local declared in the block keeps its key '
                 'only if its declaration moves too'),
    'stmtperm': ('the statements written in the listed order', '', ''),
    'declinit': ('the two initialised declarations exchanged', 'FE-O12', 'the two keys exchange too (score-neutral)'),
    'cmpswap': ('compare operands exchanged with the mirrored operator (a < b -> b > a)', 'FE-O3', ''),
    'condswap': ('`a && b` -> `b && a` (same for ||)', 'FE-O4', ''),
    'opsplit': ('`v = X op Y;` -> `v = X; v op= Y;`', 'FE-O8', ''),
    'opassign': ('`L = L op Y` -> `L op= Y`', 'FE-O8', ''), 'opjoin': ('`L op= Y` -> `L = L op Y`', 'FE-O8', ''),
    'armswap': ('`if (c) A else B` -> `if (<inverse compare>) B else A`; a non-compare condition gets `!(c)`',
                'FE-O3', 'inverse compare and `!` are DIFFERENT IL: try both'),
    'guard': ('`if (c) { A; return; } F` -> `if (!c) { F; return; } A`', 'FE-O3 FE-O6', ''),
    'unguard': ('the guard rewritten as `if (c) { rest }`', 'FE-O3', ''),
    'elsewrap': ('the code after an if that returns becomes its `else { }` arm', 'FE-O6',
                 'adds the dead jump + label of FE-O6'),
    'elseunwrap': ('the else arm of an if whose arm returns is written after the if', 'FE-O6', 'drops the dead jump'),
    'tailonce': ('the statements repeated before both returns written once after the if', '', ''),
    'taildup': ('the statements after the if copied into the if arm before a return', '', ''),
    'chain': ('`b = c; a = c;` -> `a = b = c;`', 'FE-O7', ''),
    'unchain': ('`a = b = c;` -> `b = c; a = b;` (or `a = c;`)', 'FE-O7', ''),
    'for2while': ('`for (i; c; inc) { B }` -> `i; while (c) { B inc; }`', 'FE-O5', 'a `for (int i` declaration also '
                  'loses its dead load statement (FE-O5)'),
    'while2for': ('`while (c) { B last; }` -> `for (; c; last) { B }`', 'FE-O5', ''),
    'ptrwalk': ('`v[j]` in the loop -> `*v` with `v++` in the increment (comma)', 'FE-O5', 'the increment becomes one '
                'comma node (j++, v++)'),
    'callinto': ('the call result stored into the existing dead local instead of a new one', 'FE-K2', ''),
    'nameinto': ('the value stored into the existing dead local instead of a new one', 'FE-K2', ''),
    'caseswap': ('two case labels of the switch exchanged in source order', 'FE-K4', ''),
    'keyshift': ('N more symbols declared before the function (G10: a prototype, an extern, a static member)', 'FE-K1',
                 'only the residue mod 64 of the function\'s own address constants matters'),
    'commute': ('operands of the commutative operator exchanged', '', ''),
    'rse1': ('register-search single decision (ra1): no IL edit; see deep10 levers (block count, named local)', '', ''),
}

KIND_RX = [
    ('unname', r'^local \w+ \(line \d+, `.*`\) removed'), ('armswap', r'condition inverted and the two arms'),
    ('guard', r'written as a guard'), ('unguard', r'^guard at line'), ('elsewrap', r'rest of the block written as its else'),
    ('elseunwrap', r'the else arm written as the code after'), ('tailonce', r'written once after the if'),
    ('taildup', r'copied into the if arm'), ('chain', r'chained assignment'), ('unchain', r'written as two stores'),
    ('for2while', r'written as a while loop'), ('while2for', r'written as a for loop'),
    ('stmtperm', r'^statements at lines .* written in the order'), ('movestmt', r'moved (up|down) past'),
    ('callname', r'the result of .* named in a local'), ('name', r'named in a new local'),
    ('copy', r'`T c = \w+;` and the later reads'), ('paramcopy', r'^parameter '),
    ('dupread', r'read .* again instead of'), ('merge', r'merged into one symbol'),
    ('declinit', r'initialised declarations of'), ('condswap', r'compound condition exchanged'),
    ('cmpswap', r'compare operands exchanged'), ('opsplit', r'op= ?'), ('ptrwalk', r'pointer walk|ptrwalk'),
    ('keyshift', r'unit context|keyshift'), ('rse1', r'rse1'),
]


def kinds_of(h):
    """ilsolve human text (one or several edits joined by ' + ') -> [(kind, part)]"""
    try:
        import ilmap
        parts = ilmap.split_hints(h)
    except Exception:  # pylint: disable=broad-except
        parts = [p.strip() for p in h.split(' + ')]
    out = []
    for p in parts:
        k = next((k for k, rx in KIND_RX if re.search(rx, p)), None)
        if k is None:
            # short tags used in il_targets.md (`name+movexblk`, `movestmt: ...`)
            for w in re.findall(r'[a-z0-9]+', p.split(':')[0]):
                if w in PREDICT:
                    out.append((w, p))
            continue
        out.append((k, p))
    return out


def explain(h):
    lines = []
    for k, p in kinds_of(h) or [('?', h)]:
        form, rules, side = PREDICT.get(k, ('no model entry', '', ''))
        lines.append('  [%s] %s\n      source: %s%s%s' % (k, p[:110], form, ('\n      rules: ' + rules) if rules else '',
                                                        ('\n      IL side effects: ' + side) if side else ''))
    return '\n'.join(lines)


# ------------------------------------------------------------------------------------------------ generators
def _ilm():
    import ilmap
    return ilmap


def block_end(lines, i, lim):
    """index of the line holding the '}' that closes the first '{' at or after line i (None if unbalanced)"""
    d = 0
    opened = False
    for j in range(i, lim):
        s = re.sub(r'//.*', '', lines[j])
        s = re.sub(r'"(?:\\.|[^"\\])*"', '""', s)
        for ch in s:
            if ch == '{':
                d += 1
                opened = True
            elif ch == '}':
                d -= 1
                if opened and d == 0:
                    return j
    return None


def enclosing_end(lines, i, span):
    """the line of the '}' closing the block that contains line i"""
    d = 0
    for j in range(i, span[1]):
        s = re.sub(r'//.*', '', lines[j])
        for ch in s:
            if ch == '{':
                d += 1
            elif ch == '}':
                d -= 1
                if d < 0:
                    return j
    return None


INV = {'<': '>=', '>=': '<', '>': '<=', '<=': '>', '==': '!=', '!=': '=='}


def invert(cond):
    """[(desc, text)] inverted spellings of a condition (FE-O3: the forms are different IL, so offer each)"""
    c = cond.strip()
    out = []
    m = re.match(r'^(.*?)\s*(<=|>=|==|!=|<|>)\s*(.*)$', c)
    if m and '&&' not in c and '||' not in c and '?' not in c:
        out.append(('invcmp', '%s %s %s' % (m.group(1), INV[m.group(2)], m.group(3))))
    if c.startswith('!') and not c.startswith('!='):
        inner = c[1:].strip()
        if inner.startswith('(') and inner.endswith(')'):
            inner = inner[1:-1]
        out.append(('unnot', inner))
    out.append(('not', '!(%s)' % c))
    return out


def _if_at(lines, span, h, word='if'):
    il = _ilm()
    m = re.search(r'(?:at )?line (\d+) \(`(.*?)`\)', h)
    if not m:
        return None
    i = il.locate(lines, span, m.group(2), int(m.group(1)) - 1)
    if i is None:
        return None
    mm = re.search(r'\b%s\s*\((.*)\)\s*\{\s*$' % word, lines[i].rstrip())
    if not mm:
        return None
    return i, mm


def g_armswap(lines, span, h):
    if 'condition inverted and the two arms' not in h:
        return []
    r = _if_at(lines, span, h)
    if not r:
        return []
    i, mm = r
    e1 = block_end(lines, i, span[1])
    if e1 is None:
        return []
    if re.match(r'^\s*\}\s*else\s*\{\s*$', lines[e1]):
        e2 = block_end(lines, e1, span[1])
        a, b = lines[i + 1:e1], lines[e1 + 1:e2]
        tail = lines[e2:]
    elif e1 + 1 < span[1] and re.match(r'^\s*else\s*\{\s*$', lines[e1 + 1]):
        e2 = block_end(lines, e1 + 1, span[1])
        a, b = lines[i + 1:e1], lines[e1 + 2:e2]
        tail = lines[e2:]
    else:
        return []
    if e2 is None:
        return []
    out = []
    ind = _ilm().indent_of(lines[i])
    nl = _ilm().eol(lines)
    for d, c in invert(mm.group(1)):
        head = lines[i][:mm.start(1)] + c + lines[i][mm.end(1):]
        new = lines[:i] + [head] + b + ['%s} else {%s' % (ind, nl)] + a + tail
        out.append(('armswap/%s' % d, new))
    return out


def g_elsewrap(lines, span, h):
    if 'rest of the block written as its else' not in h:
        return []
    r = _if_at(lines, span, h)
    if not r:
        return []
    i, _ = r
    e1 = block_end(lines, i, span[1])
    if e1 is None:
        return []
    end = enclosing_end(lines, e1 + 1, span)
    if end is None or end <= e1 + 1:
        return []
    il = _ilm()
    ind, nl = il.indent_of(lines[i]), il.eol(lines)
    body = ['\t' + l if l.strip() else l for l in lines[e1 + 1:end]]
    new = lines[:e1] + ['%s} else {%s' % (ind, nl)] + body + ['%s}%s' % (ind, nl)] + lines[end:]
    return [('elsewrap', new)]


def g_elseunwrap(lines, span, h):
    if 'the else arm written as the code after' not in h:
        return []
    r = _if_at(lines, span, h)
    if not r:
        return []
    i, _ = r
    e1 = block_end(lines, i, span[1])
    if e1 is None or not re.match(r'^\s*\}\s*else\s*\{\s*$', lines[e1]):
        return []
    e2 = block_end(lines, e1, span[1])
    if e2 is None:
        return []
    il = _ilm()
    ind, nl = il.indent_of(lines[i]), il.eol(lines)
    body = [l[1:] if l.startswith('\t') else l for l in lines[e1 + 1:e2]]
    return [('elseunwrap', lines[:e1] + ['%s}%s' % (ind, nl)] + body + lines[e2 + 1:])]


def g_unchain(lines, span, h):
    m = re.search(r'line (\d+) \(`(.*?)`\): `a = b = c` written as two', h)
    if not m:
        return []
    il = _ilm()
    i = il.locate(lines, span, m.group(2), int(m.group(1)) - 1)
    if i is None:
        return []
    mm = re.match(r'^(\s*)([^=;]+?)\s*=\s*([^=;]+?)\s*=\s*([^;]+);(.*)$', lines[i].rstrip('\r\n'))
    if not mm:
        return []
    ind, a, b, c, rest = mm.groups()
    nl = il.eol(lines)
    out = []
    for d, second in (('reread', b), ('value', c)):
        new = lines[:i] + ['%s%s = %s;%s%s' % (ind, b, c, rest, nl), '%s%s = %s;%s' % (ind, a, second, nl)] + lines[i + 1:]
        out.append(('unchain/%s' % d, new))
    return out


def g_chain(lines, span, h):
    m = re.search(r'lines (\d+), (\d+): two stores of one value written as one', h)
    if not m:
        return []
    i, j = int(m.group(1)) - 1, int(m.group(2)) - 1
    if not (span[0] <= i < j < span[1]):
        return []
    m1 = re.match(r'^(\s*)([^=;]+?)\s*=\s*([^;]+);\s*$', lines[i].rstrip('\r\n'))
    m2 = re.match(r'^(\s*)([^=;]+?)\s*=\s*([^;]+);\s*$', lines[j].rstrip('\r\n'))
    if not (m1 and m2):
        return []
    nl = _ilm().eol(lines)
    # b = c; a = c|b;  ->  a = b = c;
    new = lines[:i] + ['%s%s = %s = %s;%s' % (m1.group(1), m2.group(2), m1.group(2), m1.group(3), nl)] + \
        lines[i + 1:j] + lines[j + 1:]
    return [('chain', new)]


def g_for2while(lines, span, h):
    if 'written as a while loop' not in h:
        return []
    r = _if_at(lines, span, h, 'for')
    if not r:
        return []
    i, mm = r
    parts = mm.group(1).split(';')
    if len(parts) != 3:
        return []
    init, cond, inc = (p.strip() for p in parts)
    e = block_end(lines, i, span[1])
    if e is None or any(re.search(r'\bcontinue\s*;', l) for l in lines[i + 1:e]):
        return []                          # a continue would skip the moved increment (ilsolve offers none either)
    il = _ilm()
    ind, nl = il.indent_of(lines[i]), il.eol(lines)
    head = ([ind + init + ';' + nl] if init else []) + ['%swhile (%s) {%s' % (ind, cond or '1', nl)]
    new = lines[:i] + head + lines[i + 1:e] + ([ind + '\t' + inc + ';' + nl] if inc else []) + lines[e:]
    return [('for2while', new)]


def g_while2for(lines, span, h):
    if 'written as a for loop' not in h:
        return []
    r = _if_at(lines, span, h, 'while')
    if not r:
        return []
    i, mm = r
    e = block_end(lines, i, span[1])
    if e is None:
        return []
    k = e - 1
    while k > i and not lines[k].strip():
        k -= 1
    last = lines[k].strip()
    if k <= i or not last.endswith(';') or last.startswith(('if', 'return', 'break', 'continue')):
        return []
    il = _ilm()
    head = lines[i][:len(lines[i]) - len(lines[i].lstrip())] + 'for (; %s; %s) {%s' % (mm.group(1), last[:-1], il.eol(lines))
    return [('while2for', lines[:i] + [head] + lines[i + 1:k] + lines[k + 1:])]


def g_unname(lines, span, h):
    m = re.search(r'^local (\w+) \(line (\d+), `(.*?)`\) removed: its value .* written inline at its one use '
                  r'\(line (\d+)\)', h)
    if not m:
        return []
    il = _ilm()
    v = m.group(1)
    i = il.locate(lines, span, m.group(3), int(m.group(2)) - 1)
    if i is None:
        return []
    dm = re.match(r'^\s*[\w:<>\s\*&]+?\b%s\s*=\s*(.+);\s*$' % re.escape(v), lines[i].rstrip('\r\n'))
    if not dm:
        return []
    init = dm.group(1).strip()
    if re.search(r'[-+*/<>&|^?%]', init) and not (init.startswith('(') and init.endswith(')')):
        init = '(%s)' % init
    j0 = int(m.group(4)) - 1
    rd = re.compile(r'\b%s\b' % re.escape(v))
    cand = [j for j in range(i + 1, span[1]) if rd.search(lines[j])]
    if len(cand) != 1:
        return []
    j = cand[0]
    _ = j0
    new = lines[:i] + lines[i + 1:j] + [rd.sub(init, lines[j], 1)] + lines[j + 1:]
    return [('unname %s' % v, new)]


GENS_FE = [('unname', g_unname), ('armswap', g_armswap), ('elsewrap', g_elsewrap), ('elseunwrap', g_elseunwrap),
           ('chain', g_chain), ('unchain', g_unchain), ('for2while', g_for2while), ('while2for', g_while2for)]


def gen_fe(lines, span, h):
    out = []
    for _, g in GENS_FE:
        try:
            out += g(lines, span, h)
        except Exception:  # pylint: disable=broad-except
            pass
    return out


# ------------------------------------------------------------------------------------------------ rows / measure
def rows(path):
    out = []
    for l in open(path, encoding='utf-8'):
        if not l.startswith('| 0x'):
            continue
        c = [x.strip() for x in l.strip().strip('|').split('|')]
        if len(c) < 4:
            continue
        out.append((c[0], c[1], c[2], c[3]))
    return out


def cmd_rows(path):
    for fn, unit, sc, h in rows(path):
        ks = kinds_of(h)
        print('%s %s (%s)' % (fn, unit, sc))
        for k, p in ks or [('?', h)]:
            form = PREDICT.get(k, ('no model entry: run ilsolve again for the edit text',))[0]
            print('    %-9s -> %s' % (k, form))


def cmd_gens(addr, h, src):
    il = _ilm()
    unit = il.unit_of(addr, src)
    path = src or lr2paths.srcfile(unit)
    lines = open(path, newline='').read().splitlines(True)
    span = il.fn_span(lines, addr)
    for d, new in gen_fe(lines, span, h):
        print('== %s' % d)
        import difflib
        for l in difflib.unified_diff(lines[span[0]:span[1] + 5], new[span[0]:span[1] + 8], lineterm='', n=0):
            print(l.rstrip())


def cmd_measure(unit, addr, spec, name=None, target=None):
    il = _ilm()
    import ildiff as D
    import runpy
    V = runpy.run_path(spec)['VARIANTS']
    name = name or next(iter(V))
    path = lr2paths.srcfile(il.unit_of(addr))
    text = open(path, newline='').read()
    new = text
    crlf = CRLF in text
    for old, rep in V[name]:
        if crlf and CRLF not in old:
            old, rep = old.replace(LF, CRLF), rep.replace(LF, CRLF)
        if old not in new:
            sys.exit('fepredict: hunk not found: %r' % old[:60])
        new = new.replace(old, rep, 1)
    da = il.fe_capture(unit, text, 'fpA')
    db = il.fe_capture(unit, new, 'fpB')
    import c2replay_il as IL
    mangled = IL.Unit(da).find('0x%x' % addr).f['name']
    A, B = D.FnIL(da, mangled), D.FnIL(db, mangled)
    print('canon distance %.2f' % D.distance(A, B))
    for f in D.explain(A, B):
        print('  %s: %s' % (f.get('kind'), f.get('human')))
    ua, ub = IL.Unit(da), IL.Unit(db)
    fa, fb = ua.find(mangled), ub.find(mangled)
    ka = [r.f['key'] for r in ua.body(fa)[1] if 'key' in r.f]
    kb = [r.f['key'] for r in ub.body(fb)[1] if 'key' in r.f]
    print('own keys %d -> %d (FE-K2/K6: each added local shifts every later key of the unit +1)' % (len(ka), len(kb)))
    print('unit key count %s -> %s' % (ua.glr.prims[3][2], ub.glr.prims[3][2]))
    if target:
        T = D.FnIL(target, mangled)
        print('distance to target: base %.2f, variant %.2f' % (D.distance(A, T), D.distance(B, T)))
        for f in D.explain(B, T):
            print('  residual %s: %s' % (f.get('kind'), f.get('human')))


def main():
    a = sys.argv[1:]
    if not a or a[0] in ('-h', '--help'):
        print(__doc__)
        return
    if a[0] == 'rules':
        for r, t in RULES:
            print('%-7s %s' % (r, t))
    elif a[0] == 'explain':
        print(explain(' '.join(a[1:])))
    elif a[0] == 'rows':
        cmd_rows(a[1] if len(a) > 1 else os.path.join(ROOT, 'notes', 'il_targets.md')
                 if os.path.exists(os.path.join(ROOT, 'notes', 'il_targets.md')) else os.path.join((os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))), 'notes', 'il_targets.md'))
    elif a[0] == 'gens':
        src = a[a.index('--src') + 1] if '--src' in a else None
        cmd_gens(int(a[1], 16), a[2], src)
    elif a[0] == 'measure':
        nm = a[a.index('--name') + 1] if '--name' in a else None
        cmd_measure(a[1], int(a[2], 16), a[a.index("--variant") + 1], nm, a[a.index("--target") + 1] if "--target" in a else None)
    else:
        print(__doc__)


if __name__ == '__main__':
    main()
