#!/usr/bin/env python3
"""devscan.py - find match-only devices in src/ and classify their REACH (what else moves if one is removed).

usage: python tools/devscan.py [--src DIR] [--notes DIR] [--out FILE.tsv] [--summary] [--verify]
  --verify human check list: every `compensating` row and every counted HEADER-WIDE row, the current source line
           (one line of context) beside the inventory row(s) naming the file; flags a cited file:line whose
           backticked tokens are gone (stale after a rename / line shift). `compensating` is keyword-matched on
           the comment text: this listing is how a person confirms it. Goes to stderr when --out is given.
  --src    source dir (default: <repo>/src)
  --notes  notes dir holding reccmp.json, match_only_inventory.md (default $LR2_SHARED/notes)
  --out    TSV path (default stdout)
  --summary  print totals (kind x reach) to stderr

Columns: file line addr func kind sub reach units fn100 marked compensating held inv fn_match note
 kind   RAWOFF VOLATILE GOTO UNITSWITCH STEER INLINE_HELPER LOCALCOPY LAYOUT OTHER (see notes/device_reach.md)
 reach  FUNCTION | UNIT | HEADER-WIDE | LINK-WIDE   (JUDGED from location + keywords; units/fn100 are MEASURED)
 units  FUNCTION: 1; UNIT: 1; HEADER-WIDE: number of .cpp units whose include closure has the header;
        LINK-WIDE: number of other source files naming the global (or the includers for a header)
 fn100  functions at matching == 1.0 (reccmp.json) in the exposed units (FUNCTION: this function only)
 marked a `match-only` / device comment within 4 lines of the construct
 compensating  Y when the comment says the construct offsets a missing real declaration (JUDGED, keyword based)
 held   tokens of tools/rename_hold.txt appearing within 2 lines or in the function signature
 inv    Y/N: the hand inventory (match_only_inventory.md) has a row naming this file and a nearby line / address / construct
Rules: a line that is only a `// original:` hazard is never a device.
"""
import os, re, sys, json, collections

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def args():
    a = {'src': os.path.join(ROOT, 'src'), 'notes': os.path.join(os.environ.get('LR2_SHARED', ROOT), 'notes'),
         'out': None, 'summary': False, 'invrows': False, 'verify': False}
    it = iter(sys.argv[1:])
    for x in it:
        if x == '--summary':
            a['summary'] = True
        elif x == '--verify':
            a['verify'] = True
        elif x == '--invrows':
            a['invrows'] = True
        elif x in ('--src', '--notes', '--out'):
            a[x[2:]] = next(it)
    return a


def strip_code(lines):
    """-> list of code-only lines (comments, strings, char literals blanked)."""
    out, inblk = [], False
    for ln in lines:
        s, i, n, buf = ln, 0, len(ln), []
        while i < n:
            if inblk:
                j = s.find('*/', i)
                if j < 0:
                    i = n
                else:
                    inblk, i = False, j + 2
                continue
            c = s[i]
            if c == '/' and i + 1 < n and s[i + 1] == '*':
                inblk = True
                i += 2
            elif c == '/' and i + 1 < n and s[i + 1] == '/':
                break
            elif c in '"\'':
                j = i + 1
                while j < n and s[j] != c:
                    j += 2 if s[j] == '\\' else 1
                buf.append(c + c)
                i = j + 1
            else:
                buf.append(c)
                i += 1
        out.append(''.join(buf))
    return out


INC = re.compile(r'^\s*#\s*include\s+"([^"]+)"')


class Scope:
    """per-line scope info: infunc, intype, func name/addr, depth."""

    def __init__(self, lines, code):
        self.info = []
        stack, hdr = [], ''
        cur_addr = None
        pend_addr = None
        func_name = None
        func_addr = None
        func_line = None
        for k, (raw, c) in enumerate(zip(lines, code)):
            m = re.match(r'\s*//\s*FUNCTION:\s*\w+\s+(0x[0-9a-fA-F]+)', raw)
            if m:
                pend_addr = m.group(1).lower()
            if c.lstrip().startswith('#'):
                self.info.append((bool(func_name), func_name, func_addr, len(stack), bool(stack and stack[-1][0] == 'type'), func_line))
                continue
            start_state = (bool(func_name), func_name, func_addr, len(stack), bool(stack and stack[-1][0] == 'type'), func_line)
            for ch in c:
                if ch == '{':
                    h = ' '.join(hdr.split())
                    infunc = any(s[0] == 'func' for s in stack)
                    if infunc:
                        kind = 'block'
                    elif re.match(r'^(typedef\s+)?(template\s*<.*?>\s*)?(struct|class|union|enum|namespace)\b', h) and '(' not in h.split(':')[0]:
                        kind = 'type'
                    elif h.startswith('extern'):
                        kind = 'ns'
                    elif '=' in h and ')' not in h.split('=')[-1]:
                        kind = 'init'
                    elif '(' in h:
                        kind = 'func'
                    else:
                        kind = 'init'
                    stack.append((kind, k))
                    if kind == 'func':
                        func_name = h[-90:] if h else '?'
                        func_addr = pend_addr
                        func_line = k
                        pend_addr = None
                        start_state = (True, func_name, func_addr, len(stack), False, func_line)
                    hdr = ''
                elif ch == '}':
                    if stack:
                        kind, _ = stack.pop()
                        if kind == 'func':
                            func_name = func_addr = func_line = None
                    hdr = ''
                elif ch == ';':
                    hdr = ''
                else:
                    hdr += ch
            hdr += ' '
            self.info.append(start_state)


def load(srcdir):
    files = {}
    for fn in sorted(os.listdir(srcdir)):
        if fn.endswith(('.cpp', '.h', '.inc')):
            with open(os.path.join(srcdir, fn), encoding='latin-1') as f:
                files[fn] = f.read().split('\n')
    return files


def verify(A, rows, files, inv_files):
    """--verify listing (stderr when --out is set, else stdout after the TSV): compensating + counted header-wide rows"""
    out = sys.stderr if A['out'] else sys.stdout
    sel = [r for r in rows if r[10] == 'Y' or (r[6] == 'HEADER-WIDE' and r[15] == 'Y')]
    sel.sort(key=lambda r: (r[10] != 'Y', r[0], r[1]))
    stale = 0
    print('\n=== VERIFY: %d rows (%d compensating, %d counted header-wide) ===' % (
        len(sel), sum(1 for r in sel if r[10] == 'Y'), sum(1 for r in sel if r[10] != 'Y')), file=out)
    for r in sel:
        fn, line = r[0], r[1]
        ls = files[fn]
        print('\n[%s] src/%s:%d  %s  reach=%s kind=%s  inv=%s' % (
            'COMPENSATING' if r[10] == 'Y' else 'header-wide', fn, line, r[3] or '(file scope)', r[6], r[4], r[12]), file=out)
        for k in range(max(0, line - 2), min(len(ls), line + 1)):
            print('  %s %4d| %s' % ('>' if k == line - 1 else ' ', k + 1, ls[k].rstrip()[:150]), file=out)
        rowsn = inv_files.get(fn, [])
        if r[12].startswith('Y:'):
            want = int(r[12][2:])
            rowsn = [x for x in rowsn if x[0] == want] or rowsn
        for no, ln in rowsn[:2]:
            print('  INV %4d| %s' % (no, ln.strip()[:190]), file=out)
            for m in re.finditer(re.escape(fn) + r':(\d+)(?:-(\d+))?', ln):
                lo = int(m.group(1))
                shown = ls[lo - 1].strip()[:90] if 0 < lo <= len(ls) else '(past end of file)'
                near = ' '.join(ls[max(0, lo - 16):lo + 15])
                toks = [t for t in re.findall(r'`([^`]{4,})`', ln) if ' '.join(t.split())]
                bad = bool(toks) and not any(' '.join(t.split()) in ' '.join(near.split()) for t in toks)
                if not toks:   # generated rows quote the source line itself: it must still be at that line
                    head = ' '.join(ls[lo - 1].split())[:40] if 0 < lo <= len(ls) else ''
                    bad = bool(head) and head not in ' '.join(ln.split()) and head not in ' '.join(near.split()) and 'devscan' in ln
                stale += bad
                print('       cites %s:%d -> %s%s' % (fn, lo, shown, '   ** STALE: its quoted text is not at that line **' if bad else ''), file=out)
        if not rowsn:
            print('  INV (no inventory row names %s)' % fn, file=out)
    print('\nstale inventory citations: %d' % stale, file=out)


def main():
    A = args()
    files = load(A['src'])
    code = {fn: strip_code(ls) for fn, ls in files.items()}
    # include graph
    direct = {fn: [m.group(1) for ln in ls for m in [INC.match(ln)] if m and m.group(1) in files] for fn, ls in files.items()}

    def closure(fn):
        seen, st = set(), [fn]
        while st:
            x = st.pop()
            for y in direct.get(x, []):
                if y not in seen:
                    seen.add(y)
                    st.append(y)
        return seen
    cpps = [f for f in files if f.endswith('.cpp')]
    includers = collections.defaultdict(set)
    for c in cpps:
        for h in closure(c):
            includers[h].add(c)
    # reccmp
    match = {}
    try:
        with open(os.path.join(A['notes'], 'reccmp.json')) as f:
            for e in json.load(f)['data']:
                if e.get('type') == 1 and 'matching' in e and not e.get('stub'):
                    match[e['address'].lower()] = e['matching']
    except Exception as e:
        print('warn: no reccmp.json (%s)' % e, file=sys.stderr)
    unit_fns = {}
    for c in cpps:
        unit_fns[c] = [m.group(1).lower() for ln in files[c] for m in [re.match(r'\s*//\s*FUNCTION:\s*\w+\s+(0x[0-9a-fA-F]+)', ln)] if m]
    fn100 = {c: sum(1 for a in unit_fns[c] if match.get(a, 0) >= 0.99999) for c in cpps}
    # hold tokens
    hold = []
    try:
        for ln in open(os.path.join(ROOT, 'tools', 'rename_hold.txt')):
            ln = ln.split('#')[0].strip()
            if ln:
                hold.append(ln.split()[0])
    except Exception:
        pass
    holdre = re.compile(r'\b(' + '|'.join(map(re.escape, hold)) + r')\b') if hold else None
    # inventory
    inv_rows = []
    try:
        for i, ln in enumerate(open(os.path.join(A['notes'], 'match_only_inventory.md'), encoding='utf-8', errors='replace')):
            if ln.strip():
                inv_rows.append((i + 1, ln))
    except Exception:
        pass
    inv_files = collections.defaultdict(list)
    for no, ln in inv_rows:
        for m in set(re.findall(r'([A-Za-z0-9_]+\.(?:cpp|h))', ln)):
            inv_files[m].append((no, ln))

    def inv_has(fn, line, addr, ctext):
        for no, ln in inv_files.get(fn, []):
            if addr and addr in ln.lower():
                return str(no)
            for m in re.finditer(re.escape(fn) + r':(\d+)(?:-(\d+))?', ln):
                lo, hi = int(m.group(1)), int(m.group(2) or m.group(1))
                if lo - 15 <= line <= hi + 15:
                    return str(no)
            for t in re.findall(r'`([^`]{6,})`', ln):
                tt = ' '.join(t.split())
                if tt and tt in ' '.join(ctext.split()):
                    return str(no)
            if not re.findall(r'0x[0-9a-f]{6}', ln.lower()) and not re.search(re.escape(fn) + r':\d+', ln) and ctext:
                # prose row naming the file with no address/line: match on a distinctive identifier of the construct
                for w in re.findall(r'[A-Za-z_][A-Za-z0-9_]{6,}', ctext):
                    if w in ln:
                        return str(no)
        return ''

    rows = []

    def emit(fn, k, kind, sub, text, force_reach=None, extra_note=''):
        ls, cs = files[fn], code[fn]
        sc = SC[fn].info[k]
        infunc, fname, faddr, depth, intype, fline = sc
        near = ' '.join(ls[max(0, k - 4):k + 3])
        marked = bool(re.search(r'match-only|device|steer|G10|D3[5-8]|S14|I[0-9]+\b', ' '.join(ls[max(0, k - 4):k + 2]))) and bool(re.search(r'match-only', near, re.I))
        if sub == 'layout comment':
            marked = True
        ctext = ls[k]
        # reach
        ishdr = fn.endswith('.h')
        reach = None
        low = near.lower()
        if re.search(r'comdat|link order|linker (does not )?(fold|merg)|folded by the linker|linker folded|folded with', low) and kind in ('LOCALCOPY', 'INLINE_HELPER', 'STEER', 'SHAPE', 'LAYOUT'):
            reach = 'LINK-WIDE'
        elif ishdr:
            reach = 'HEADER-WIDE'
        elif kind in ('LAYOUT',):
            reach = 'UNIT'
        elif kind == 'UNITSWITCH':
            reach = force_reach or 'UNIT'
        elif kind == 'INLINE_HELPER':
            reach = 'UNIT'
        elif kind == 'LOCALCOPY' and not infunc:
            reach = 'UNIT'
        elif infunc:
            reach = 'FUNCTION'
            if fname and 'FUN_inline_' in fname:
                reach = 'UNIT'
            if re.search(r'\bstatic\b', cs[k]):
                reach = 'UNIT'
            if re.search(r'every caller|callers|other functions|unit-wide|\bcounter\b|\bD3[5-8]\b|\bD10\b|\bG10\b|symbol count', near):
                reach = 'UNIT'
        else:
            reach = 'UNIT'
        if force_reach and reach == 'UNIT' and kind != 'UNITSWITCH':
            reach = force_reach
        # LINK-WIDE for non-static globals referenced elsewhere
        if reach == 'UNIT' and not ishdr and not infunc and kind in ('LAYOUT', 'LOCALCOPY', 'SHAPE', 'STEER'):
            m = re.match(r'\s*(?!static|struct|class|typedef|#)[\w:<>\*&\s]+?\b([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(=|;)', cs[k])
            if m and '(' not in cs[k] and not re.search(r'\bstatic\b', cs[k]):
                ident = m.group(1)
                others = [o for o in files if o != fn and re.search(r'\b' + re.escape(ident) + r'\b', ' '.join(code[o]))]
                if others:
                    reach = 'LINK-WIDE'
                    extra_note += ' global %s named in %d other files' % (ident, len(others))
                    units, f100 = len(others), sum(fn100.get(o, 0) for o in others if o.endswith('.cpp'))
                    return finish(fn, k, kind, sub, reach, units, f100, marked, faddr, fname, near, extra_note)
        if reach == 'FUNCTION':
            units, f100 = 1, 1 if (faddr and match.get(faddr, 0) >= 0.99999) else 0
        elif reach == 'UNIT':
            units, f100 = 1, fn100.get(fn, 0)
        else:
            inc = includers.get(fn, set()) if ishdr else {fn}
            units, f100 = len(inc), sum(fn100.get(c, 0) for c in inc)
            if ishdr and not inc:
                units = 0
        finish(fn, k, kind, sub, reach, units, f100, marked, faddr, fname, near, extra_note)

    def finish(fn, k, kind, sub, reach, units, f100, marked, faddr, fname, near, extra_note):
        ls = files[fn]
        low = near.lower()
        comp = 'N'
        near2 = ' '.join(ls[max(0, k - 3):k + 4]).lower()
        if re.search(r'stand-ins?|stands? in for|stop-gap|placeholder|real (class|declaration|header|ctor|constructor|member)|declare the real|missing (real )?(declaration|header|class)|our linker does not fold', near2) and 'match-only' in near2:
            comp = 'Y'
        if kind == 'LAYOUT' and re.search(r'symbol count|symbols|\+\d+ |counter|\bpad|weigh|one name per|declaration ahead|guardcount', near2):
            comp = 'Y'
        if kind == 'LAYOUT' and re.search(r'kept out of|keeps its symbol count|flips a|shifts a|shifted a', near2) and 'pad' not in near2 and 'weigh' not in near2:
            comp = 'N'  # a constraint on the header, not a pad
        ctxt = ' '.join(ls[max(0, k - 2):k + 3]) + ' ' + (fname or '')
        held = sorted(set(holdre.findall(ctxt))) if holdre else []
        ctext = ' '.join(ls[max(0, k - 1):k + 2])
        inv = inv_has(fn, k + 1, faddr, ctext)
        if not inv and sub.startswith(('define LR2_UNIT_', 'branch LR2_UNIT_')):
            inv = next((str(no) for no, ln in inv_rows if 'LR2_UNIT_PI' in ln), '')
        m = re.search(r'(match-only.*)', near)
        note = (m.group(1)[:110] if m else ls[k].strip()[:110]) + (' |' + extra_note if extra_note else '')
        fm = match.get(faddr) if faddr else None
        rows.append([fn, k + 1, faddr or '', (fname or '')[-50:].strip(), kind, sub, reach, units, f100,
                     'Y' if marked else 'N', comp, ','.join(held), ('Y:' + inv) if inv else 'N',
                     ('%.3f' % fm) if fm is not None else '', note.replace('\t', ' '),
                     'N' if (kind in ('INLINE_HELPER', 'LOCALCOPY', 'RAWOFF', 'GOTO') and not marked) or sub.startswith('cross-thread') else 'Y'])

    SC = {fn: Scope(files[fn], code[fn]) for fn in files}

    def marker_kind(t):
        t = t.lower()
        if 'volatile' in t:
            return 'VOLATILE', 'comment'
        if re.search(r'\bgoto\b|\blabel\b|\bs14\b', t):
            return 'GOTO', 'comment'
        if re.search(r'\bpad|g10|d10|d3[5-8]|symbol count|static counter|\.bss|bss order|guard', t):
            return 'LAYOUT', 'comment'
        if re.search(r'twin|inline_depth|inline budget|budget|fun_inline|helper|\bi[0-9]+\b|out.of.line', t):
            return 'INLINE_HELPER', 'comment'
        if re.search(r'size.bump|dead|g12|register|unused|self.assign|temp|keeps|spill|local', t):
            return 'STEER', 'comment'
        if re.search(r'cast|view|copy|struct|placement|function pointer|thiscall|reinterpret', t):
            return 'LOCALCOPY', 'comment'
        if re.search(r'raw|offset|\(char\*\)', t):
            return 'RAWOFF', 'comment'
        return 'SHAPE', 'comment'

    marker_lines = collections.defaultdict(list)  # fn -> [(k, kind)]
    for fn in files:
        ls, cs = files[fn], code[fn]
        for k, raw in enumerate(ls):
            if re.match(r'\s*//\s*original:', raw) and 'match-only' not in raw:
                continue
            if 'match-only' in raw:
                # comment block continuation text for kind
                t = raw + ' ' + ' '.join(ls[k + 1:k + 3] if raw.strip().startswith('//') else [])
                pre = ' '.join(l for l in ls[max(0, k - 3):k] if l.strip().startswith('//')) if not raw.strip().startswith('//') else ''
                kind, sub = marker_kind(raw.split('match-only', 1)[1] + ' ' + pre + ' ' + ' '.join(l for l in ls[k + 1:k + 3] if l.strip().startswith('//')))
                emit(fn, k, kind, 'marker', raw)
                marker_lines[fn].append((k, kind))
    # pattern rows (skip when a same-kind marker is within 6 lines before / 2 after: the marker row stands for it)
    def covered(fn, k, kind):
        return any(mk == kind and -2 <= k - mk0 <= 6 for mk0, mk in marker_lines[fn])

    lay_done = {}
    rawre = re.compile(r'\bAT\s*\(|\bCS_F32\s*\(')
    castre = re.compile(r'\((?:unsigned\s+)?(?:char|BYTE|byte|uint8_t)\s*\*\)')
    numre = re.compile(r'\+\s*(?:0x[0-9a-fA-F]+|\d+)\b')
    fpre = re.compile(r'\(\s*(?:void|int|float|char\s*\*?|unsigned\s+int)\s*\(\s*(?:__thiscall|__fastcall|__stdcall|__cdecl)?\s*\*\s*\)')
    for fn in files:
        ls, cs = files[fn], code[fn]
        ishdr = fn.endswith('.h')
        pragma_open = None
        for k, c in enumerate(cs):
            raw = ls[k]
            if c.lstrip().startswith('#define') and rawre.search(c):
                continue
            if c.lstrip().startswith('#'):
                m = re.match(r'\s*#\s*define\s+(LR2_(?:MODEL_UNIT|DTOR\w*|UNK0X48\w*|UNIT_\w+|GM_MEMBER)\b)', c)
                if m and not covered(fn, k, 'UNITSWITCH'):
                    emit(fn, k, 'UNITSWITCH', 'define ' + m.group(1), raw)
                    continue
                m = re.match(r'\s*#\s*(?:if|ifdef|ifndef|elif)\b.*\b(LR2_(?:MODEL_UNIT|DTOR\w*|UNK0X48\w*|UNIT_\w+|GM_MEMBER))\b', c)
                if m and ishdr:
                    emit(fn, k, 'UNITSWITCH', 'branch ' + m.group(1), raw)
                    continue
                m = re.match(r'\s*#\s*pragma\s+(inline_depth|optimize|auto_inline|inline_recursion)\s*\((.*?)\)', c)
                if m:
                    arg = m.group(2).strip()
                    # a pragma range: reach FUNCTION when it covers <= 1 annotated function, else UNIT
                    end = None
                    for j in range(k + 1, len(cs)):
                        mm = re.match(r'\s*#\s*pragma\s+' + m.group(1) + r'\s*\(', cs[j])
                        if mm:
                            end = j
                            break
                    nfun = sum(1 for j in range(k, end if end else len(cs)) if re.match(r'\s*//\s*FUNCTION:', ls[j]))
                    emit(fn, k, 'UNITSWITCH', 'pragma %s(%s) covers %d fn%s' % (m.group(1), arg, nfun, '' if end else ' to EOF'), raw,
                         force_reach='FUNCTION' if (nfun <= 1 and end) else None)
                    continue
                continue
            if re.search(r'\b(G10|D10|D3[5-8])\b|symbol count|static counter', raw) and '//' in raw and 'match-only' not in raw \
                    and not covered(fn, k, 'LAYOUT') and k - 1 not in lay_done.setdefault(fn, set()) \
                    and not re.search(r'^\s*//\s*original:', raw):
                lay_done[fn].add(k)
                emit(fn, k, 'LAYOUT', 'layout comment', raw)
            if rawre.search(c) or (castre.search(c) and numre.search(c) and not re.search(r'memcpy|memset|sizeof|strcpy|strlen|strcmp', c)):
                if not covered(fn, k, 'RAWOFF'):
                    emit(fn, k, 'RAWOFF', 'AT/CS_F32' if rawre.search(c) else 'char* cast + offset', raw)
            if re.search(r'\bvolatile\b', c) and not covered(fn, k, 'VOLATILE'):
                th = fn.startswith(('wavstream', 'network', 'netsession', 'memmanager', 'controller'))
                emit(fn, k, 'VOLATILE', 'cross-thread (JUDGED real)' if (th and 'match-only' not in ' '.join(ls[max(0, k - 3):k + 1])) else 'volatile device', raw)
            if re.search(r'\bgoto\b', c) and not covered(fn, k, 'GOTO'):
                emit(fn, k, 'GOTO', 'goto', raw)
            if fpre.search(c) and not covered(fn, k, 'LOCALCOPY'):
                emit(fn, k, 'LOCALCOPY', 'function-pointer cast', raw)
            if re.search(r'\bnew\s*\(\s*(?:operator\s+new|\w+)', c) and not covered(fn, k, 'LOCALCOPY') and not re.search(r'\bnew\s*\(\s*(?:std::nothrow)', c):
                emit(fn, k, 'LOCALCOPY', 'placement new', raw)
            m = re.match(r'\s*(?:static\s+|inline\s+|__forceinline\s+)*(?:[\w:\*&<>]+\s+)+(FUN_inline_\w+)\s*\(', c)
            if m and re.search(r'\{|\)\s*$', c) and not c.rstrip().endswith(';') and not covered(fn, k, 'INLINE_HELPER'):
                if SC[fn].info[k][0] is False:
                    emit(fn, k, 'INLINE_HELPER', 'FUN_inline_ def ' + m.group(1), raw)
            m = re.match(r'\s*(struct|class)\s+(\w+)\s*(?::[^{;]*)?\{?\s*$', c)
            if m and SC[fn].info[k][3] == 0 and not c.rstrip().endswith(';') and not covered(fn, k, 'LOCALCOPY'):
                nm = m.group(2)
                if (not ishdr) or re.search(r'(Inl|Bits|View|Byte|Pad|Guard|Copy)$', nm):
                    emit(fn, k, 'LOCALCOPY', 'file-local %s %s' % (m.group(1), nm) if not ishdr else 'header view %s' % nm, raw)
            if re.search(r'GuardCount\b', c) and re.match(r'\s*struct', c) and not covered(fn, k, 'LAYOUT'):
                emit(fn, k, 'LAYOUT', 'guard-count pad', raw)
    # tsv
    cols = ['file', 'line', 'addr', 'func', 'kind', 'sub', 'reach', 'units', 'fn100', 'marked', 'compensating', 'held', 'inv', 'fn_match', 'note', 'counted']
    out = open(A['out'], 'w', encoding='utf-8', newline='\n') if A['out'] else sys.stdout
    out.write('\t'.join(cols) + '\n')
    for r in sorted(rows, key=lambda r: (r[0], r[1], r[4])):
        out.write('\t'.join(str(x) for x in r) + '\n')
    if A['out']:
        out.close()
    if A['verify']:
        verify(A, rows, files, inv_files)
    if A['invrows']:
        grp = collections.OrderedDict()
        for r in sorted(rows, key=lambda r: (r[0], r[4], r[1])):
            if r[15] == 'Y' and r[12] == 'N' and not r[5].startswith(('define LR2_UNIT_', 'branch LR2_UNIT_')):
                grp.setdefault((r[0], r[4], r[6]), []).append(r)
        for (f, kind, reach), rs in grp.items():
            lines = ','.join(str(r[1]) for r in rs[:6]) + ('...' if len(rs) > 6 else '')
            addrs = ','.join(sorted(set(r[2] for r in rs if r[2])))[:60]
            why = rs[0][14].replace('|', '/')[:140]
            print('| src/%s:%s | %s | %s x%d (%s) | %s | %s |' % (f, lines, addrs or '(file scope)', kind, len(rs), reach, why, 'DEVICE (devscan, reach ' + reach + (', compensating' if any(r[10] == 'Y' for r in rs) else '') + ')'))
    if A['summary']:
        t = collections.Counter((r[4], r[6]) for r in rows)
        for k in sorted(t):
            print('%-14s %-12s %d' % (k[0], k[1], t[k]), file=sys.stderr)
        print('total', len(rows), file=sys.stderr)


if __name__ == '__main__':
    main()
