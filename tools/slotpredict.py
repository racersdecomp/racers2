#!/usr/bin/env python
"""slotpredict.py - REVERSE MAP for the frame solver (frev1, 2026-12-07): which ORDINARY source edit gives the
frame-time reference change that `slotorder.py --solve` asks for.

  python tools/slotpredict.py src/unit.cpp --fn 0xADDR                    # take the solver's best candidates
  python tools/slotpredict.py src/unit.cpp --fn 0xADDR --want _src+1@100 --want _ext+3 [--want 'MERGE _i = _g']
  python tools/slotpredict.py --table                                       # the measured event table only

For each wanted change (OBJ+k / OBJ-k / MERGE A = B) it lists the source lines where an event of the measured table
(below; probes build/scratch-frev1/p1.cpp, p2.cpp in w/frev1, counted with slotorder --refs in the real c2) yields
that delta on that object, with the object's reference walk (line, opcode, use/def) so a matcher can see WHERE the
reference has to appear. `@N` (walk position) matters: an object moves forward in L only past strictly smaller
counts, so +1 placed before the competitor reaches its count is a different answer from +1 at the end; check with
`slotorder --add OBJ@N=k` before believing a "+2" (0x4c3540: the solver's `_src+2` is really ONE reference at the
first-scan push, position 100 = a register reload, not a count event).

Event table (k = change of the named object's frame-time count; 0 = re-spelling that copy-prop / CSE removes, FR-1):
  FOLD   +2  `x = expr; r = Inline(x);` (by-value inline param folded into x) vs `r = Inline(expr);` (FR-13; e1 4 vs 2)
  MERGE  sum one declaration reused for two lifetimes (memory symbols always; spilled loop counters too: 0x4ce7a0
             `i` reused for the group loop = MERGE _i = _g, 90.46 -> 91.57) vs two locals (e4 4 vs 2+2)
  ASMSC  +2  per two-instruction __asm inline (FloatToInt / Ftoi) outside the block of an ADDRESS-TAKEN local when its
             declaration moves one scope out (FR-9 / ASM-DEF; f3 7 vs 5); -2 moving it in
  REREAD +1  a second read of a memory-resident local / member across a call (e5 2 vs 3; f5 member read twice e+1)
  CALLGAP +9 a call between in-place float member updates and their read: every updated member stored + reloaded
             (f1e 6 -> 15; roughly +2..3 per updated member)
  ADDRMB  +1 `take(&v.a)` instead of a scalar copy `int a = v.a; take(&a)`: the member joins the aggregate (e8)
  FST    +1  an original `fst [slot]` (x87 store kept + value reused) = fstp + fld at frame time (fr2 phantom (2))
  ---- measured 0 (do not try for a count change) ----
  copy into a local before one use (e2) | `x += k` vs `x = x + k` (e3) | `x++` vs other update (e10) |
  `for` vs `while` (e9) | const& vs by-value inline on an already escaped local (e6) | member via pointer local (e7)
  | named aggregate vs temporary argument (f6: same count, other symbol) | decl-init vs decl + assignment (f2) |
  length spelling: macro / by-value 3-float inline / const& member / by-value Vector (f1a-d) | font src spellings:
  subscript, operand order, compound, assignment-in-argument, named offset, cast (0x4c3540, 13 forms flat)
Register candidates (plain int / pointer locals): their count is SPILL CODE (store per def, reload per use not in a
register); a wanted +1 on one is usually a reload decided by the register allocator (FR-2 / FR-16): fix registers.
"""
import argparse
import os
import re
import subprocess
import sys

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)

EVENTS = __doc__.split('Event table')[1].split('Register candidates')[0]


def run_slotorder(unit, fn, extra):
    cmd = [sys.executable, os.path.join(TOOLDIR, 'slotorder.py'), unit, '--fn', fn] + extra
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr


def fn_start(unit, addr):
    """line number of the function's opening brace (walk line L1)."""
    lines = open(os.path.join(ROOT, unit) if not os.path.isabs(unit) else unit, errors='replace').read().split('\n')
    for i, l in enumerate(lines):
        if re.match(r'//\s*(FUNCTION|STUB):\s*LEGORACERS2\s+%s\b' % re.escape(addr), l, re.I):
            for j in range(i + 1, min(i + 40, len(lines))):
                if lines[j].startswith('{'):
                    return j + 1, lines
    return None, lines


def parse_walk(text):
    """walk lines `    L123 mov 78:_src/d ...` -> list of (pos, L, opcode, obj, u/d)."""
    out = []
    for l in text.split('\n'):
        m = re.match(r'\s+L(\d+) (\S+) (.*)$', l)
        if not m:
            continue
        for p, obj, ud in re.findall(r'(\d+):(\S+?)/([ud])', m.group(3)):
            out.append((int(p), int(m.group(1)), m.group(2), obj, ud))
    return out


def parse_counts(text):
    c = {}
    for name, n in re.findall(r'(\S+?)\((\d+) refs, \d+ B\)', text):
        c.setdefault(name, int(n))
    return c


KEYWORDS = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'do', 'else', 'operator'}


def decl_type(lines, start, end, var):
    """declared type text of a local (first declaration in the function), '' if not found."""
    for i in range(start - 1, end):
        m = re.search(r'(?:^|[;(,{]\s*|\s)((?:const\s+|unsigned\s+)?[A-Za-z_]\w*(?:\s*[*&])*)\s*\b%s\b\s*(=|;|\[|,|\))'
                      % re.escape(var), lines[i])
        if m and m.group(1).split()[0] not in KEYWORDS | {'return', 'delete', 'new', 'case', 'goto'}:
            return re.sub(r'\s+', '', m.group(1))
    return ''


def reuse_partners(walk, counts, lines, start, end, var, k):
    """named locals of the same declared type whose walk line span does not overlap var's: `reuse one variable`."""
    span = lambda o: [L for p, L, op, obj, ud in walk if obj == o]
    mine = span('_' + var)
    if not mine:
        return []
    t = decl_type(lines, start, end, var)
    out = []
    for o, n in counts.items():
        if not o.startswith('_') or o == '_' + var or o[1:].startswith('p_'):
            continue
        s = span(o)
        if not s or (min(s) <= max(mine) and min(mine) <= max(s)):
            continue
        if t and decl_type(lines, start, end, o[1:]) == t:
            out.append((abs(n - k), o, n, min(s) + start - 1, max(s) + start - 1))
    return sorted(out)


def solve_wants(text, top):
    best = []
    for l in text.split('\n'):
        m = re.match(r'\s+(\d+)/(\d+) votes cnt-bad (\d+)\s+<- (.*)$', l)
        if m:
            best.append((int(m.group(3)), -int(m.group(1)), m.group(4).strip()))
    best.sort()
    out = [b[2] for b in best[:top]]
    # MERGE rows rank low on votes but are the cheapest author edit (0x4ce7a0: `MERGE _i = _g` at 100/120 votes was the
    # +1.11 win while the 120/120 rows had no source form): always add the best named-named MERGE rows
    merges = [b for b in best if b[2].startswith('MERGE _') and ' = _' in b[2]]
    out += [b[2] for b in merges[:2] if b[2] not in out]
    return out


def inline_names(lines):
    """inline functions visible in the unit (defined in it or in src/*.h it includes): name -> has __asm."""
    names = {}
    srcs = ['\n'.join(lines)]
    for inc in re.findall(r'#include\s+"([^"]+)"', srcs[0]):
        p = os.path.join(ROOT, 'src', inc)
        if os.path.exists(p):
            srcs.append(open(p, errors='replace').read())
    for s in srcs:
        for m in re.finditer(r'\binline\b[^;{(]*?\b(\w+)\s*\(([^)]*)\)\s*(const\s*)?\{', s):
            if m.group(1) in KEYWORDS:
                continue
            body = s[m.end():m.end() + 600]
            names[m.group(1)] =('__asm' in body.split('\n}')[0], m.group(2))
    return names


def sites(lines, start, end, pat):
    return [(i + 1, lines[i].strip()) for i in range(start - 1, end) if re.search(pat, lines[i])]


def predict(unit, addr, wants, show_walk=True):
    start, lines = fn_start(unit, addr)
    if not start:
        sys.exit('slotpredict: no FUNCTION annotation for %s in %s' % (addr, unit))
    depth, end = 0, start
    for i in range(start - 1, len(lines)):
        depth += lines[i].count('{') - lines[i].count('}')
        if depth == 0:
            end = i + 1
            break
    wtext = run_slotorder(unit, addr, ['--walk'])
    walk = parse_walk(wtext)
    counts = parse_counts(wtext)
    inl = inline_names(lines)
    asm_inl = [n for n, (a, _) in inl.items() if a]
    print('# %s %s: function lines %d-%d, %d walk refs, %d inline functions (%d with __asm)' %
          (unit, addr, start, end, len(walk), len(inl), len(asm_inl)))
    for w in wants:
        print('\n== WANT %s' % w)
        mm = re.match(r'MERGE (\S+?)(?:#\d+)?(?:\(@\d+\))? = (\S+?)(?:#\d+)?(?:\(@\d+\))?$', w)
        parts = [w] if mm else w.split()
        if mm:
            a, b = mm.group(1), mm.group(2)
            print('  MERGE (sum of counts): write ONE variable for %s and %s at the scope covering both' % (a, b))
            for o in (a, b):
                ln = sorted({L + start - 1 for p, L, op, obj, ud in walk if obj == o})
                print('    %s refs %s at lines %s' % (o, counts.get(o, '?'), ln[:12]))
                if o.startswith('t#') or o.startswith('k4#'):
                    print('    %s is a compiler temp / inline local: a merge with it = FOLD (inline argument spelling) '
                          'or FOLLOWS registers (FR-15)' % o)
            continue
        for part in parts:
            m = re.match(r'(\S+?)([+-])(\d+)(@\w+)?$', part)
            if not m:
                print('  (cannot parse %r)' % part)
                continue
            o, sign, k, at = m.group(1), m.group(2), int(m.group(3)), m.group(4) or ''
            refs = [(p, L + start - 1, op, ud) for p, L, op, obj, ud in walk if obj == o]
            var = o[1:] if o.startswith('_') else None
            print('-- %s%s%d%s (now %s refs)' % (o, sign, k, at, counts.get(o, '?')))
            if show_walk:
                print('   walk: ' + ' '.join('%d:L%d:%s/%s' % (p, l, op, ud) for p, l, op, ud in refs[:24]))
            if not var:
                print('   compiler temp / inline local: no direct source spelling; FOLD candidates = the inline call it '
                      'belongs to (write the argument as an expression or through a named local)')
                continue
            asmdef = sum(1 for r in refs if r[2] == 'op191')
            decl = sites(lines, start, end, r'\b[\w:<>]+[\s*&]+%s\b\s*(=|;|\[|,)' % re.escape(var))
            calls = []
            for n, (has_asm, _) in inl.items():
                for ln, t in sites(lines, start, end, r'\b%s\s*\([^;]*\b%s\b' % (re.escape(n), re.escape(var))):
                    calls.append((ln, n, has_asm, t))
            assigns = sites(lines, start, end, r'(^|[^=!<>])\b%s\s*=[^=]' % re.escape(var))
            reads = [(p, l) for p, l, op, ud in refs if ud == 'u']
            if sign == '+':
                if k >= 2:
                    for ln, t in assigns:
                        rhs = t.split('=', 1)[1].strip().rstrip(';')
                        for n, (has_asm, _) in inl.items():
                            hits = sites(lines, start, end, r'\b%s\s*\(' % re.escape(n))
                            for hl, ht in hits:
                                if rhs and rhs[:20] in ht:
                                    print('   FOLD +2: line %d calls %s(<expr of %s>) - write `%s = expr;` and pass %s'
                                          % (hl, n, var, var, var))
                    print('   ASMSC +2/asm insn: %d asm DEFs now; asm inlines in this unit: %s' %
                          (asmdef, ', '.join(asm_inl[:6]) or '-'))
                    if decl:
                        print('     declaration(s): ' + '; '.join('%d: %s' % d for d in decl[:3]) +
                              ' -> move one scope OUT so an asm inline call falls inside its scope (address-taken only)')
                rp = reuse_partners(walk, counts, lines, start, end, var, k)
                for d, o, n, l0, l1 in rp[:4]:
                    print('   MERGE %s: reuse %s for %s (same type %s, lines %d-%d, %d refs%s)' %
                          ('=k' if d == 0 else '~k', var, o[1:], decl_type(lines, start, end, var), l0, l1, n,
                           ', exact' if d == 0 else ''))
                if not rp:
                    print('   MERGE: no same-type named local with a disjoint lifetime')
                print('   REREAD +1 (memory-resident only): re-read %s after a call instead of a cached copy; reads now at '
                      'walk %s' % (var, [p for p, l in reads][:10]))
                if at.startswith('@') and at[1:].isdigit():
                    print('   position %s: the reference must appear before walk position %s (src line ~%s)' %
                          (at, at[1:], next((l for p, l, op, ud in refs if p >= int(at[1:])), '?')))
            else:
                for ln, n, has_asm, t in calls:
                    print('   FOLD -2: line %d passes %s to inline %s: pass the expression instead (%s)' % (ln, var, n, t[:90]))
                if asmdef:
                    print('   ASMSC -%d: %d asm DEFs; declare %s in the innermost block of its uses' % (asmdef, asmdef, var))
                print('   SPLIT: a second local for a later lifetime takes those references away (memory symbols)')
    print('\nflat events (measured 0, do not spend attempts): copy into a local, compound vs a = a op b, for vs while,'
          ' temp vs named argument, decl-init vs assignment, length spelling.')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--want', action='append', default=[])
    ap.add_argument('--top', type=int, default=3, help='solver candidates to map when no --want is given')
    ap.add_argument('--table', action='store_true')
    a = ap.parse_args()
    if a.table:
        print('Event table' + EVENTS)
        return
    if not a.unit or not a.fn:
        ap.error('unit and --fn are required')
    wants = a.want
    if not wants:
        st = run_slotorder(a.unit, a.fn, ['--orig', '--solve'])
        wants = solve_wants(st, a.top)
        print('# solver candidates (lowest cnt-bad, most votes): %s' % wants)
    predict(a.unit, a.fn, wants)


if __name__ == '__main__':
    main()
