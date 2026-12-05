#!/usr/bin/env python3
"""duparm.py - DUP-ARM variants: write the else arm of `if (A && B) {T} else {E}` twice (worker fr4, 2026-12-05).

  python tools/duparm.py src/unit.cpp 0xADDR [0xADDR ...] [--spec OUT.py] [--run] [--jobs N]
  python tools/duparm.py --sweep LIST [--out DIR] [--jobs N]      LIST: lines `0xADDR` (non-100 functions)

Why (notes/vc6_register_allocation.md "fr4 additions", rule DUP-ARM): c2 ranks the global register priorities and
counts frame references BEFORE it cross-jumps identical arms. An arm written twice

    if (A) { if (B) { T } else { E } } else { E }        instead of      if (A && B) { T } else { E }

compiles to the SAME instructions (the two E blocks are merged afterwards), but while the registers are chosen
there is one more block: every value referenced in E gains references (priority +N_b x 2^depth x cost each), every
range that lives through the extra block loses N_b x 2^depth, and every memory-resident local referenced in E gains
frame-time references (stack slot order). 0x4c46e0: `this` 102 -> 86 (below the p_x0 load, which then is coloured
before x and does not inherit x's copy preference), mip 188 -> 220 (above z), prevMip 4 -> 5 frame references:
79.37 -> 100.
Signs in a diff: slotorder --solve asks for `X+1` / `X+2` on a local whose FINAL reference count already equals the
original's; regwhatif wants a long-lived value (this) a few points lower with every instruction equal.

Variants generated per if / else found inside the function (text between its FUNCTION marker and the next one):
  and<line>_<k>   `if (a1 && .. && an) T else E`   ->  `if (a1..ak) { if (ak+1..an) T else E } else E`   (E twice)
  or<line>_<k>    `if (a1 || .. || an) T else E`   ->  `if (a1..ak) T else if (ak+1..an) T else E`       (T twice)
  tail<line>      `if (c) T else E  S; return r;`  ->  `if (c) { T S; return r; } else { E S; return r; }`   (DUP-TAIL:
                  the statements after the if / else, when they leave the function, at the end of BOTH arms).
                  0x507910 scList32::Add: the key's priority 10 -> >= 27 (it must be popped before the hoisted
                  m_end temporary at 26; measured with regsplit --force), 88.12 -> 100.
  h_<inline>_...  the same variants inside the body of every header inline the function calls (one level): the
                  inline's blocks are the caller's blocks when the registers are chosen.
--run scores them with tools/fscore.py and prints the variants that differ from base, best first. --sweep does this
for every address of LIST (grouped per unit) and writes DIR/<unit>.txt + DIR/summary.txt.
Only the text is rewritten: every variant has the same statements in the same order, so behaviour is unchanged."""
import argparse
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MARK = re.compile(r'^// (?:FUNCTION|STUB): LEGORACERS2 (0x[0-9a-fA-F]+)', re.M)


def match_close(s, i, op, cl):
    """s[i] == op; index of the matching cl, skipping string / char literals and comments; -1 if none."""
    depth = 0
    n = len(s)
    while i < n:
        c = s[i]
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n and s[i] != q:
                if s[i] == '\\':
                    i += 1
                i += 1
        elif s.startswith('//', i):
            j = s.find('\n', i)
            i = n if j < 0 else j
        elif s.startswith('/*', i):
            j = s.find('*/', i)
            i = n if j < 0 else j + 1
        elif c == op:
            depth += 1
        elif c == cl:
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def skip_ws(s, i):
    n = len(s)
    while i < n:
        if s[i].isspace():
            i += 1
        elif s.startswith('//', i):
            j = s.find('\n', i)
            i = n if j < 0 else j + 1
        elif s.startswith('/*', i):
            j = s.find('*/', i)
            i = n if j < 0 else j + 2
        else:
            break
    return i


def split_top(cond):
    """(operator, [operands]) of the top-level && / || chain of cond, or (None, [cond])."""
    depth = 0
    cuts = {'&&': [], '||': []}
    i = 0
    n = len(cond)
    while i < n:
        c = cond[i]
        if c in '"\'':
            q = c
            i += 1
            while i < n and cond[i] != q:
                if cond[i] == '\\':
                    i += 1
                i += 1
        elif c in '([':
            depth += 1
        elif c in ')]':
            depth -= 1
        elif depth == 0 and cond.startswith('&&', i):
            cuts['&&'].append(i)
            i += 1
        elif depth == 0 and cond.startswith('||', i):
            cuts['||'].append(i)
            i += 1
        elif depth == 0 and c in '?':
            return None, [cond]
        i += 1
    op = '||' if cuts['||'] else ('&&' if cuts['&&'] else None)
    if op is None:
        return None, [cond]
    parts = []
    last = 0
    for p in cuts[op]:
        parts.append(cond[last:p].strip())
        last = p + 2
    parts.append(cond[last:].strip())
    return op, parts


def function_span(src, addr):
    want = int(addr, 16)
    marks = [(m.start(), int(m.group(1), 16)) for m in MARK.finditer(src)]
    for k, (pos, a) in enumerate(marks):
        if a == want:
            end = marks[k + 1][0] if k + 1 < len(marks) else len(src)
            return pos, end
    return None


def body_span(src, lo, hi):
    """(index of the body's `{`, index of its `}`) of the first function definition at / after lo, or None."""
    b0 = src.find('{', lo, hi)
    if b0 < 0:
        return None
    b1 = match_close(src, b0, '{', '}')
    if b1 < 0:
        return None
    return b0, b1


def block_end(src, i, limit):
    """index of the `}` that closes the block containing position i (scan forward), or -1."""
    depth = 0
    n = min(len(src), limit + 1)
    while i < n:
        c = src[i]
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n and src[i] != q:
                if src[i] == '\\':
                    i += 1
                i += 1
        elif src.startswith('//', i):
            j = src.find('\n', i)
            i = n if j < 0 else j
        elif src.startswith('/*', i):
            j = src.find('*/', i)
            i = n if j < 0 else j + 1
        elif c == '{':
            depth += 1
        elif c == '}':
            if depth == 0:
                return i
            depth -= 1
        i += 1
    return -1


ALL_CLASSES = ('and', 'or', 'tail', 'tailn', 'undup', 'a', 'b', 'c', 'd', 'e', 'f')


def gen(src, lo, hi, prefix='', hdr=None, classes=ALL_CLASSES):
    """variants for every if / else inside src[lo:hi] (hi = index of the function's closing brace)."""
    out = {}
    cl = set(classes)
    # class e: long tails (more than 6 statements, nested braces allowed)
    max_stmts, max_len, brace_ok = (30, 2500, True) if 'e' in cl else (6, 600, False)

    def add(name, old, new):
        if src.count(old) != 1:
            return
        out[prefix + name] = [(hdr, old, new) if hdr else (old, new)]

    for m in re.finditer(r'\bif\s*\(', src[lo:hi]):
        i0 = lo + m.start()
        p0 = lo + m.end() - 1
        p1 = match_close(src, p0, '(', ')')
        if p1 < 0:
            continue
        b0 = skip_ws(src, p1 + 1)
        if b0 >= len(src) or src[b0] != '{':
            continue
        b1 = match_close(src, b0, '{', '}')
        e0 = skip_ws(src, b1 + 1)
        if b1 < 0:
            continue
        if not src.startswith('else', e0) or (src[e0 + 4].isalnum() or src[e0 + 4] == '_'):
            # tailn: an if WITHOUT else whose arm falls into the following statements S (which leave the function):
            # `if (c) { T } S; return r;` -> `if (c) { T S; return r; } S; return r;`  (the arm repeats the tail)
            e = block_end(src, b1 + 1, hi)
            Tn = src[b0:b1 + 1]
            if e > 0 and not re.search(r'\b(?:return|break|continue|goto)\b[^;{}]*;\s*\}$', Tn):
                S = src[b1 + 1:e].strip()
                if ('tailn' in cl and S and (brace_ok or '{' not in S) and len(S) <= max_len - 200
                        and S.count(';') <= max_stmts - 1 and 'case ' not in S
                        and (re.search(r'\breturn\b[^;]*;\s*$', S) or e == hi)):
                    ln = src.count('\n', 0, i0) + 1
                    stop = '' if re.search(r'\breturn\b[^;]*;\s*$', S) else '\nreturn;'
                    add('tailn%d' % ln, src[i0:e], 'if (%s) {%s\n%s%s\n}\n%s\n' % (src[p0 + 1:p1], Tn[1:-1].rstrip(),
                                                                                   S, stop, S))
            continue
        c0 = skip_ws(src, e0 + 4)
        if src[c0] != '{':
            continue        # else if chain: leave it
        c1 = match_close(src, c0, '{', '}')
        if c1 < 0 or c1 >= hi:
            continue
        cond = src[p0 + 1:p1]
        T = src[b0:b1 + 1]
        E = src[c0:c1 + 1]
        line = src.count('\n', 0, i0) + 1
        # DUP-TAIL: the statements after the if / else, up to the end of the block, written at the end of BOTH arms.
        # Only when that tail leaves the function (ends in `return`, or the block is the function body) and is a
        # few plain statements. 0x507910: key priority 10 -> >= 27, 88.12 -> 100.
        e = block_end(src, c1 + 1, hi)
        if e > 0:
            S = src[c1 + 1:e].strip()
            plain = (S and (brace_ok or '{' not in S) and len(S) <= max_len and S.count(';') <= max_stmts
                     and 'case ' not in S)
            leaves = re.search(r'\breturn\b[^;]*;\s*$', S) or e == hi
            if plain and 'tail' in cl:
                # `tail` = the tail leaves the function; `tailb` = it runs on to the end of an inner block (the two
                # copies are still cross-jumped: both arms end with the same instructions and the same successor).
                new = 'if (%s) {%s\n%s\n} else {%s\n%s\n}\n' % (cond, T[1:-1].rstrip(), S, E[1:-1].rstrip(), S)
                add(('tail%d' if leaves else 'tailb%d') % line, src[i0:e], new)
                # partial tails: only the first k statements of S go into the arms
                cuts = [j for j, ch in enumerate(S) if ch == ';' and S.count('(', 0, j) == S.count(')', 0, j)]
                for k in range(1, min(len(cuts), 9 if 'e' in cl else 3)):
                    head, rest = S[:cuts[k - 1] + 1], S[cuts[k - 1] + 1:]
                    if re.match(r'\s*(?:return|break|continue|goto)\b', head.split(';')[-2] if ';' in head else head):
                        break
                    new = 'if (%s) {%s\n%s\n} else {%s\n%s\n}\n%s\n' % (cond, T[1:-1].rstrip(), head, E[1:-1].rstrip(),
                                                                       head, rest)
                    add('tail%dp%d' % (line, k), src[i0:e], new)
        # undup: the INVERSE. Both arms end with the same plain statements in our source: write them once after the
        # if / else (slotorder --solve `X-N`, or a value that needs a LOWER priority).
        tl = [x for x in T[1:-1].split('\n') if x.strip()]
        el = [x for x in E[1:-1].split('\n') if x.strip()]
        k = 0
        while (k < min(len(tl), len(el)) and tl[-1 - k].strip() == el[-1 - k].strip()
               and tl[-1 - k].strip().endswith(';') and '{' not in tl[-1 - k] and '}' not in tl[-1 - k]):
            k += 1
        if 'undup' in cl and 0 < k < min(len(tl), len(el)):
            common = '\n'.join(tl[len(tl) - k:])
            add('undup%d' % line, src[i0:c1 + 1], 'if (%s) {\n%s\n} else {\n%s\n}\n%s\n' % (
                cond, '\n'.join(tl[:len(tl) - k]), '\n'.join(el[:len(el) - k]), common))
        op, parts = split_top(cond)
        if op is None or len(parts) < 2 or not ({'and', 'or'} & cl):
            continue
        old = src[i0:c1 + 1]
        for k in range(1, len(parts)):
            a = (' %s ' % op).join(parts[:k])
            b = (' %s ' % op).join(parts[k:])
            if op == '&&':
                if 'and' in cl:
                    add('and%d_%d' % (line, k), old, 'if (%s) { if (%s) %s else %s } else %s' % (a, b, T, E, E))
            elif 'or' in cl:
                add('or%d_%d' % (line, k), old, 'if (%s) %s else if (%s) %s else %s' % (a, T, b, T, E))
    out.update(gen_extra(src, lo, hi, prefix, hdr, cl, max_stmts, max_len, brace_ok))
    return out


LEAVES = re.compile(r'\b(?:return|goto)\b[^;{}]*;\s*\}?\s*$')
KW_LOOP = re.compile(r'\b(for|while|switch|do)\b')


def parse_arm(src, i, limit):
    """(start, end) of the statement at i: a braced block (end = its `}`) or a plain one-line statement (end = its
    `;`); None for anything else (nested if / loops without braces)."""
    i = skip_ws(src, i)
    if i >= limit:
        return None
    if src[i] == '{':
        j = match_close(src, i, '{', '}')
        return (i, j) if 0 < j < limit else None
    if re.match(r'(?:if|else|for|while|do|switch|case|default)\b', src[i:i + 8]):
        return None
    depth = 0
    j = i
    while j < limit:
        c = src[j]
        if c in '([':
            depth += 1
        elif c in ')]':
            depth -= 1
        elif c in '{}':
            return None
        elif c == ';' and depth == 0:
            return i, j
        j += 1
    return None


def shallow_breaks(src, b0, b1):
    """indexes of the `break;` statements in the block src[b0..b1] that belong to it (not to a nested loop / switch);
    None if a nested loop has no braces."""
    out = []
    i = b0 + 1
    while i < b1:
        m = re.compile(r'\b(for|while|switch|do|break)\b').search(src, i, b1)
        if not m:
            break
        w = m.group(1)
        if w == 'break':
            if re.match(r'break\s*;', src[m.start():m.start() + 12]):
                out.append(m.start())
            i = m.end()
        elif w == 'do':
            q = skip_ws(src, m.end())
            if src[q] != '{':
                return None
            i = match_close(src, q, '{', '}') + 1
        else:
            p0 = skip_ws(src, m.end())
            if src[p0] != '(':
                i = m.end()
                continue
            p1 = match_close(src, p0, '(', ')')
            q = skip_ws(src, p1 + 1)
            if src[q] == ';':
                i = q + 1
            elif src[q] == '{':
                i = match_close(src, q, '{', '}') + 1
            else:
                return None
    return out


def gen_extra(src, lo, hi, prefix, hdr, cl, max_stmts, max_len, brace_ok):
    """classes a (early-return forms), b (tail after an else-less if, unbraced / inner-block), c (loop test at top and
    bottom), d (switch arms sharing a tail)."""
    out = {}

    def add(name, old, new):
        if src.count(old) != 1:
            return
        out[prefix + name] = [(hdr, old, new) if hdr else (old, new)]

    def ok_tail(S):
        return (S and (brace_ok or '{' not in S) and len(S) <= max_len and S.count(';') <= max_stmts
                and 'case ' not in S and 'default:' not in S)

    for m in re.finditer(r'\bif\s*\(', src[lo:hi]):
        i0 = lo + m.start()
        if re.search(r'\belse\s*$', src[max(lo, i0 - 8):i0]):
            continue                                       # else-if chain
        p0 = lo + m.end() - 1
        p1 = match_close(src, p0, '(', ')')
        arm = parse_arm(src, p1 + 1, hi) if p1 > 0 else None
        if not arm:
            continue
        a0, a1 = arm
        e0 = skip_ws(src, a1 + 1)
        if src.startswith('else', e0) and not (src[e0 + 4].isalnum() or src[e0 + 4] == '_'):
            continue                                       # has an else: classes and / or / tail own those
        cond = src[p0 + 1:p1]
        T = src[a0:a1 + 1]
        Tin = T[1:-1] if T[0] == '{' else T
        e = block_end(src, a1 + 1, hi)
        if e < 0:
            continue
        S = src[a1 + 1:e].strip()
        line = src.count('\n', 0, i0) + 1
        old = src[i0:e]
        if not ok_tail(S):
            continue
        arm_leaves = bool(LEAVES.search(Tin.rstrip() + ' ')) if T[0] == '{' else bool(re.match(r'\s*(?:return|goto)\b', T))
        if arm_leaves:
            if 'a' in cl:
                # the arm returns: the rest of the block is the (implicit) else arm
                add('aelse%d' % line, old, 'if (%s) { %s\n} else {\n%s\n}\n' % (cond, Tin.strip(), S))
                add('aflip%d' % line, old, 'if (!(%s)) {\n%s\n} else { %s\n}\n' % (cond, S, Tin.strip()))
        elif 'b' in cl:
            # the arm falls into the tail: write the tail at the end of the arm too (unbraced arms, tails that end
            # an inner block rather than the function)
            leaves = re.search(r'\breturn\b[^;]*;\s*$', S) or e == hi
            if T[0] != '{' or not leaves:
                stop = '' if leaves and re.search(r'\breturn\b', S) else ('\nreturn;' if e == hi else '')
                add('btail%d' % line, old, 'if (%s) { %s\n%s%s\n}\n%s\n' % (cond, Tin.strip(), S, stop, S))

    if 'c' in cl:
        for m in re.finditer(r'\b(while|for)\s*\(', src[lo:hi]):
            i0 = lo + m.start()
            before = src[max(lo, i0 - 40):i0].rstrip()
            if before and before[-1] not in ';{}' and not before.endswith('*/'):
                continue                                   # else / unbraced-if body, labels, do { } while
            p0 = lo + m.end() - 1
            p1 = match_close(src, p0, '(', ')')
            if p1 < 0:
                continue
            b0 = skip_ws(src, p1 + 1)
            if b0 >= hi or src[b0] != '{':
                continue
            b1 = match_close(src, b0, '{', '}')
            if b1 < 0:
                continue
            B = src[b0 + 1:b1]
            head = src[p0 + 1:p1]
            line = src.count('\n', 0, i0) + 1
            old = src[i0:b1 + 1]
            if m.group(1) == 'while':
                add('while%d' % line, old, 'if (%s) { do {%s} while (%s); }' % (head, B, head))
            else:
                parts = []
                last = 0
                depth = 0
                for j, ch in enumerate(head):
                    if ch in '([':
                        depth += 1
                    elif ch in ')]':
                        depth -= 1
                    elif ch == ';' and depth == 0:
                        parts.append(head[last:j].strip())
                        last = j + 1
                parts.append(head[last:].strip())
                if len(parts) != 3 or not parts[1] or re.search(r'\bcontinue\b', B):
                    continue
                init, c, step = parts
                add('for%d' % line, old, '%s;\nif (%s) { do {%s%s; } while (%s); }' % (init, c, B, step, c)
                    if init else 'if (%s) { do {%s%s; } while (%s); }' % (c, B, step, c))

    if 'd' in cl:
        for m in re.finditer(r'\bswitch\s*\(', src[lo:hi]):
            i0 = lo + m.start()
            p0 = lo + m.end() - 1
            p1 = match_close(src, p0, '(', ')')
            b0 = skip_ws(src, p1 + 1) if p1 > 0 else -1
            if b0 < 0 or b0 >= hi or src[b0] != '{':
                continue
            b1 = match_close(src, b0, '{', '}')
            if b1 < 0:
                continue
            e = block_end(src, b1 + 1, hi)
            S = src[b1 + 1:e].strip() if e > 0 else ''
            brks = shallow_breaks(src, b0, b1)
            line = src.count('\n', 0, i0) + 1
            if brks and ok_tail(S) and (re.search(r'\breturn\b[^;]*;\s*$', S) or e == hi):
                # every arm that breaks ends with the shared tail instead
                body = src[b0:b1 + 1]
                new = body
                for q in reversed(brks):
                    q -= b0
                    new = new[:q] + '{ ' + S + (' return;' if not re.search(r'\breturn\b', S) else '') + ' }' + new[q + 6:]
                add('swtail%d' % line, src[i0:e], src[i0:b0] + new + '\n')
            if brks and len(brks) >= 2 and re.search(r'\bdefault\s*:', src[b0:b1]):
                # inverse: the statement every arm ends with (just before its break) is written once after the switch
                lines = []
                for q in brks:
                    k = src.rfind(';', b0, q - 1)
                    k0 = max(src.rfind(';', b0, k) , src.rfind('{', b0, k), src.rfind(':', b0, k)) + 1
                    lines.append((k0, k + 1, src[k0:k + 1].strip()))
                if len({x[2] for x in lines}) == 1 and lines[0][2] and 'return' not in lines[0][2]:
                    body = src[b0:b1 + 1]
                    for k0, k1, _ in reversed(lines):
                        body = body[:k0 - b0] + body[k1 - b0:]
                    add('swundup%d' % line, src[i0:b1 + 1], src[i0:b0] + body + '\n' + lines[0][2])
    return out


def header_inlines(cache={}):
    """{function name: (header file name, header text, body `{` index, body `}` index)} for bodies in src/*.h"""
    if not cache:
        d = os.path.join(ROOT, 'src')
        for fn in sorted(os.listdir(d)):
            if not fn.endswith('.h'):
                continue
            try:
                s = open(os.path.join(d, fn), errors='replace').read()      # text mode, as fscore reads it
            except OSError:
                continue
            for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\(', s):
                name = m.group(1)
                if name in ('if', 'while', 'for', 'switch', 'return', 'sizeof', 'defined') or name in cache:
                    continue
                p1 = match_close(s, m.end() - 1, '(', ')')
                if p1 < 0:
                    continue
                b0 = skip_ws(s, p1 + 1)
                if s.startswith('const', b0):
                    b0 = skip_ws(s, b0 + 5)
                if b0 < len(s) and s[b0] == '{':
                    b1 = match_close(s, b0, '{', '}')
                    if b1 > 0 and re.search(r'\b(?:else|if|while|for|switch)\b', s[b0:b1]):
                        cache[name] = (fn, s, b0, b1)
        cache.setdefault('', None)
    return cache


def variants_for(src, addr, inlines=True, classes=ALL_CLASSES):
    span = function_span(src, addr)
    if not span:
        return {}
    lo, hi = span
    bs = body_span(src, lo, hi)
    if not bs:
        return {}
    cl = set(classes)
    out = gen(src, bs[0] + 1, bs[1], classes=cl)
    if inlines:
        # bodies in headers that this function calls: the inline's blocks are this function's blocks.
        # Class f: also the inlines those inlines call (two levels; `h2_<outer>_<inner>_...`).
        hi_map = header_inlines()
        seen = set()
        for name in sorted(set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', src[bs[0]:bs[1]]))):
            h = hi_map.get(name)
            if h:
                seen.add(name)
                out.update(gen(h[1], h[2] + 1, h[3], prefix='h_%s_' % name, hdr=h[0], classes=cl))
                if 'f' in cl:
                    for n2 in sorted(set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', h[1][h[2]:h[3]]))):
                        h2 = hi_map.get(n2)
                        if h2 and n2 != name and n2 not in seen:
                            out.update(gen(h2[1], h2[2] + 1, h2[3], prefix='h2_%s_%s_' % (name, n2), hdr=h2[0],
                                           classes=cl))
    return out


def write_spec(path, variants):
    with open(path, 'w', newline='\n') as f:
        f.write('# generated by tools/duparm.py\nVARIANTS = {\n')
        for name, edits in variants.items():
            f.write(' %r: %r,\n' % (name, edits))
        f.write('}\n')


def run_fscore(unit, addrs, spec, jobs):
    cmd = [sys.executable, os.path.join(HERE, 'fscore.py')] + addrs + ['--unit', os.path.basename(unit), '--variant', spec,
                                                                      '--jobs', str(jobs)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    rows = {}
    for ln in (r.stdout + r.stderr).splitlines():
        m = re.match(r'^(\S+)\s+(0x[0-9a-f]+)\s+([\d.]+)%', ln)
        if m:
            rows.setdefault(m.group(2), {})[m.group(1)] = float(m.group(3))
    if not rows:
        sys.exit('duparm: fscore returned no scores (refused?):\n' + '\n'.join((r.stdout + r.stderr).splitlines()[-6:]))
    return rows


def report(rows, out=sys.stdout):
    gains = []
    for addr, d in sorted(rows.items()):
        base = d.get('base')
        if base is None:
            continue
        diff = sorted(((v, k) for k, v in d.items() if k != 'base' and v != base), reverse=True)
        best = diff[0] if diff else None
        out.write('%s base %.2f  variants %d  moved %d%s\n' % (addr, base, len(d) - 1, len(diff),
                  ('  best %s %.2f' % (best[1], best[0])) if best else ''))
        for v, k in diff[:6]:
            out.write('    %-16s %.2f (%+.2f)\n' % (k, v, v - base))
        if best and best[0] > base:
            gains.append((addr, base, best[0], best[1]))
    return gains


def unit_of(addr, cache={}):
    if not cache:
        d = os.path.join(ROOT, 'src')
        for fn in os.listdir(d):
            if fn.endswith('.cpp'):
                try:
                    s = open(os.path.join(d, fn), errors='replace').read()
                except OSError:
                    continue
                for m in MARK.finditer(s):
                    cache[int(m.group(1), 16)] = os.path.join(d, fn)
    return cache.get(int(addr, 16))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--spec')
    ap.add_argument('--run', action='store_true')
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--classes', default=','.join(ALL_CLASSES), help='comma list of variant classes: ' + ','.join(ALL_CLASSES))
    ap.add_argument('--sweep')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'duparm'))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    if a.sweep:
        per = {}
        for ln in open(a.sweep):
            t = ln.split()
            if t and t[0].startswith('0x'):
                u = unit_of(t[0])
                if u:
                    per.setdefault(u, []).append(t[0])
        summary = open(os.path.join(a.out, 'summary.txt'), 'a')
        for u, addrs in sorted(per.items()):
            name = os.path.basename(u)[:-4]
            if os.path.exists(os.path.join(a.out, name + '.txt')):
                continue                      # resumable
            src = open(u, errors='replace').read()
            allv = {}
            per_addr = {}
            for ad in addrs:
                v = variants_for(src, ad, classes=a.classes.split(','))
                per_addr[ad] = set(v)
                allv.update(v)
            if not allv:
                open(os.path.join(a.out, name + '.txt'), 'w').write('no if/else with a && / || condition\n')
                continue
            spec = os.path.join(a.out, name + '_spec.py')
            write_spec(spec, allv)
            rows = run_fscore(u, addrs, spec, a.jobs)
            if not rows:
                rows = run_fscore(u, addrs, spec, a.jobs)             # one retry (a transient refusal)
            if not rows:
                open(os.path.join(a.out, name + '.err'), 'w').write('fscore returned no scores')
                continue
            # a variant only counts for the function it edits
            rows = {ad: {k: v for k, v in d.items() if k == 'base' or k in per_addr.get(ad, ())}
                    for ad, d in rows.items()}
            with open(os.path.join(a.out, name + '.tmp'), 'w') as f:      # renamed when complete (resumable)
                gains = report(rows, f)
            os.replace(os.path.join(a.out, name + '.tmp'), os.path.join(a.out, name + '.txt'))
            for g in gains:
                summary.write('%s %s %.2f -> %.2f %s\n' % (name, g[0], g[1], g[2], g[3]))
                summary.flush()
                print('GAIN %s %s %.2f -> %.2f %s' % (name, g[0], g[1], g[2], g[3]), flush=True)
        return
    if not a.unit or not a.addrs:
        ap.error('unit and address needed')
    src = open(a.unit, errors='replace').read()
    allv = {}
    for ad in a.addrs:
        allv.update(variants_for(src, ad, classes=a.classes.split(',')))
    spec = a.spec or os.path.join(a.out, os.path.basename(a.unit)[:-4] + '_spec.py')
    write_spec(spec, allv)
    print('# %d variant(s) -> %s' % (len(allv), spec))
    if a.run and allv:
        report(run_fscore(a.unit, a.addrs, spec, a.jobs))


if __name__ == '__main__':
    main()
