#!/usr/bin/env python
"""localwhy.py 0xADDR [0xADDR ...] [--src FILE] [--variant SPEC NAME] [--all] | --selftest | --selftest-full

(deep1-local, 2026-11-23.) --src FILE compiles FILE in place of the unit (the file name must be the unit's name, and
every address given must be in it). Needs the original exe (LR2_SHARED/iso/install); work files in build/work-localwhy
(LR2_WORK overrides). Verdicts: NO-SCRATCH-DIFF, NOT-LOCAL, LOCAL rot+k / hint / conflict (k extra rotation steps of
the eax/ecx/edx cursor in the original before the first event), POST-PASS, UNMAPPED.

Classify a scratch-register (eax/ecx/edx) difference of a held function against the LOCAL pass of c2
(notes/vc6_register_allocation.md Q1 (a), F2): per-function round-robin cursor over {eax, ecx, edx}, hinted and
precoloured picks do not move it, busy / conflicting registers skipped.

How:
 1. tools/reglog.py logs our compile: every local-pass temporary in IL order (path rr / hint / pre, cursor, busy,
    skipped registers) plus the scheduler's issue order of the same instruction records.
 2. our /FAs listing and the original (tools/x86dis.py) are paired on register-free text (regwhy.scratch_defs);
    the local defs, put in issue order, are aligned to our listing's scratch definitions -> the ORIGINAL's register
    for each local-pass temporary.
 3. replay: for every rr temporary, the set of cursor values that give the original's register (same skip / busy
    model, busy translated to the original's registers); offset = that cursor minus ours (mod 3). A run of temps
    with offset 0 then offset k != 0 = "the original has k more rotation steps (k=2: one fewer) between A and B".
    A hint def where the original has another register = "hint differs"; a precoloured def that differs = not
    this pass.
"""
import argparse
import difflib
import os
import re
import sys
import lr2paths

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-localwhy')
os.makedirs(HERE, exist_ok=True)
sys.path.insert(0, TOOLDIR)
import reglog as rl      # noqa: E402
import regwhy as rw      # noqa: E402

SCR = ('eax', 'ecx', 'edx')
RN = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 6: 'ebp', 7: 'esi', 8: 'edi'}


def mem_disp(text):
    m = re.search(r'\[([^\]]*)\]', text)
    if not m:
        return None
    inner = m.group(1).lower().replace(' ', '')
    d = 0
    for sgn, num in re.findall(r'([+-])(0x[0-9a-f]+|[0-9][0-9a-f]*h?|\d+)\b', inner):
        try:
            if num.startswith('0x'):
                v = int(num, 16)
            elif num.endswith('h'):
                v = int(num[:-1], 16)
            else:
                v = int(num)
        except ValueError:
            continue
        d += v if sgn == '+' else -v
    return d


PHYS = ('esi', 'edi', 'ebx')


def lst_key(text):
    op = text.split()[0].lower()
    opc = 'lea' if op == 'lea' else 'mov' if op.startswith('mov') else 'x'
    r, _ = rw.written(text)
    disp, base = None, None
    t = text.lower()
    m = re.search(r'\[([^\]]*)\]', t)
    if opc in ('mov', 'lea'):
        if m and not re.search(r'ebp|esp|\$|\?', t.split(',', 1)[-1]):
            regs = re.findall(r'\b(e[a-d]x|esi|edi|ebx)\b', m.group(1))
            base = regs[0] if regs and regs[0] in PHYS else 'T' if regs else 'S'
            disp = mem_disp(t.split(',', 1)[-1]) if base != 'S' else None
        elif m or '?' in t or '$' in t:
            base = 'S'
        else:                                           # register / immediate source
            src = t.split(',', 1)[-1].strip()
            base = src if src in PHYS else 'T' if src in SCR else 'I'
    return (opc, r, base, disp)


def il_key(e, d):
    op = rl.sl.OPN.get(e['op'], 'x')
    opc = 'lea' if op == 'lea' else 'mov' if op == 'mov' else 'x'
    disp, base = None, None
    if opc in ('mov', 'lea'):
        s = e['srcs'][0] if e['srcs'] else ''
        if s.startswith('[sym') or s.startswith('k'):
            base = 'S'
        elif s.startswith('['):
            m = re.search(r'([+-]\d+)\]$', s)
            disp = int(m.group(1)) if m else 0
            b = re.match(r'\[(\w+)', s)
            b = b.group(1) if b else '?'
            base = b if b in PHYS else 'T'
        else:
            b = s.split('=')[-1]
            base = b if b in PHYS else 'T' if (b in SCR or b.startswith('t')) else 'I'
    return (opc, RN.get(d['reg'], 'r%d' % d['reg']), base, disp)


def ksim(a, b):
    return a == b


def find_line0(unit, addr):
    _, _, line = rw.find_function(addr)
    return line


def collect(addr, src=None, variant=None):
    unit, name, line = rw.find_function(addr)
    upath = src or lr2paths.srcfile(unit)
    fns, _ = rl.measure(upath, hex(addr), variant)
    if not fns:
        raise SystemExit('function not in the reglog log')
    fn = fns[0]
    text = open(src).read() if src else None
    if variant:
        sys.path.insert(0, os.path.dirname(os.path.abspath(variant[0])))
        import importlib.util
        spec = importlib.util.spec_from_file_location('vspec', variant[0])
        vm = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(vm)
        t = open(upath).read()
        for rep in vm.VARIANTS[variant[1]]:
            if len(rep) >= 2 and not rep[0].endswith('.h'):
                t = t.replace(rep[0], rep[1], *(rep[2:3] or []))
        text = t
    import iltools_selftest
    ui = rw.parse_ours(rw.our_listing(unit, name, text, headers=iltools_selftest.side_headers(src)))
    oi = rw.parse_orig(addr)
    if text is None:
        text = open(upath, errors='replace').read()
    return unit, name, header_end(text, addr), fn, ui, oi


def norm2(t):
    """register-free (scratch only) text for whole-listing alignment; callee-saved registers kept."""
    t = t.lower()
    t = re.sub(r'\b(dword|word|byte|qword) ptr\b', '', t)
    t = re.sub(r'\b(offset|flat:|short)\b', '', t)
    t = re.sub(r'_\w+\$\d*\[ebp[^\]]*\]', '[STK]', t)
    t = re.sub(r'\$t\d+\[ebp[^\]]*\]', '[STK]', t)
    t = re.sub(r'\[ebp\s*[-+][^\]]*\]', '[STK]', t)
    t = re.sub(r'\[0x[0-9a-f]{6}\]|\?\S+@@\S*|__real@\S+|\b[a-z_]\w*\s*\(\w+\)', 'SYM', t)
    t = re.sub(r'^(call|jmp|j\w+)\s+.*$', r'\1', t)
    t = re.sub(r'\b0x([0-9a-f]+)\b', lambda m: str(int(m.group(1), 16)), t)
    t = re.sub(r'\b([0-9][0-9a-f]*)h\b', lambda m: str(int(m.group(1), 16)), t)
    t = re.sub(r'\b(e[a-d]x|[a-d][lhx])\b', 'R', t)
    t = re.sub(r'\s+', '', t)
    return t


def header_end(text, addr):
    """the front end numbers lines from the LAST line of the function header (the line before a lone '{'), counted
    in the text actually compiled (a variant that adds lines above the function moves it)."""
    src = text.splitlines()
    pat = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x%x\b' % addr, re.I)
    start = next(i for i, l in enumerate(src) if pat.search(l))
    for k in range(start + 1, min(start + 12, len(src))):
        s = src[k].strip()
        if s.startswith('{'):
            return k              # 1-based number of the previous line
        if s.endswith('{'):
            return k + 1
    return start + 2


def pair_listings(oi, ui):
    ud = rw.scratch_defs(ui)
    a = [norm2(x['text']) for x in oi]
    b = [norm2(x['text']) for x in ui]
    sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
    full = {}
    for tag, a0, a1, b0, b1 in sm.get_opcodes():
        if tag == 'equal' or (tag == 'replace' and a1 - a0 == b1 - b0):
            for k in range(b1 - b0):
                full[b0 + k] = a0 + k
    u2o = {}
    for u in ud:
        j = full.get(u[0])
        if j is None:
            continue
        r, kind = rw.written(oi[j]['text'])
        if r is not None:
            u2o[u[0]] = (j, r)
    return ud, u2o, full


def local_defs(fn):
    """IL-order list of dict(line, e, d, seq) + issue position (from the scheduler's PICK order)."""
    order = {p: i for i, p in enumerate(fn['sched'].keys())}
    out = []
    for (line, op, temp, reg, path, e, d) in rl.def_seq(fn):
        s = fn['sched'].get(e['ptr'])
        pos = order[e['ptr']] if (s is not None and s[1] == temp) else None
        out.append(dict(line=line, e=e, d=d, path=path, reg=RN.get(reg, 'r%d' % reg), pos=pos, orig=None, ui=None,
                        ev=next(k for k, ev in enumerate(fn['events']) if ev is e)))
    return out


def map_defs(defs, ui, ud, u2o, line0):
    """bucket by (source line, key); k-th IL def of a bucket (issue order) = k-th listing def of the bucket.
    Buckets whose counts differ are left unmapped (ambiguous)."""
    from collections import defaultdict
    bi, bl = defaultdict(list), defaultdict(list)
    for x in sorted(defs, key=lambda x: (x['pos'] is None, x['pos'] or 0)):
        bi[(line0 + x['line'], il_key(x['e'], x['d']))].append(x)
    for u in ud:
        bl[(ui[u[0]]['src'], lst_key(ui[u[0]]['text']))].append(u)
    for k, xs in bi.items():
        us = bl.get(k, [])
        if len(us) != len(xs):
            continue
        for x, u in zip(xs, us):
            x['ui'] = u[0]
            o = u2o.get(u[0])
            if o is not None:
                x['orig'] = o[1]


def map_defs_seq(defs, ui, ud, u2o):
    issued = sorted([x for x in defs if x['pos'] is not None], key=lambda x: x['pos'])
    a = [il_key(x['e'], x['d']) for x in issued]
    b = [lst_key(ui[u[0]]['text']) for u in ud]
    sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
    for tag, a0, a1, b0, b1 in sm.get_opcodes():
        if tag == 'equal':
            for x, u in zip(issued[a0:a1], ud[b0:b1]):
                x['ui'] = u[0]
                o = u2o.get(u[0])
                if o is not None:
                    x['orig'] = o[1]


def rr_pick(cur, skip):
    for k in range(3):
        r = SCR[(cur + k) % 3]
        if r not in skip:
            return r, (cur + k + 1) % 3
    return None, cur




from localwhy_sim import prepare, simulate, show, verdict  # noqa: E402


TAILS = []


def tails(oi, ui, full):
    """tail duplication signature: two exits (ret) whose last instructions are the same sequence; the original's copies
    are textually identical (one IL site duplicated after allocation) while ours differ in a scratch register."""
    ws = lambda s: re.sub(r'\s+', ' ', s.lower())
    rets = [i for i, x in enumerate(ui) if x['text'].lower().startswith('ret')]
    seen = set()
    for x in range(len(rets)):
        for y in range(x + 1, len(rets)):
            i, j = rets[x], rets[y]
            k = 0
            while i - k >= 0 and j - k >= 0 and i - k != j - k and norm2(ui[i - k]['text']) == norm2(ui[j - k]['text']):
                k += 1
            if k < 3:
                continue
            si, sj = range(i - k + 1, i + 1), range(j - k + 1, j + 1)
            if not all(q in full for q in list(si) + list(sj)):
                continue
            ou = [ws(ui[q]['text']) for q in si] != [ws(ui[q]['text']) for q in sj]
            oo = [ws(oi[full[q]]['text']) for q in si] == [ws(oi[full[q]]['text']) for q in sj]
            key = frozenset((ui[i - k + 1]['src'], ui[j - k + 1]['src']))
            if ou and oo and key not in seen:
                seen.add(key)
                TAILS.append((ui[i - k + 1]['src'], ui[j - k + 1]['src'], k))
                print('TAIL: exits at our lines %s and %s share their last %d instructions; the original has the SAME '
                      'registers in both, ours differ -> the original wrote it ONCE (one IL site, tail-duplicated after '
                      'allocation): put the common statement after the if/else / switch (break, not return)' % (
                          ui[i - k + 1]['src'], ui[j - k + 1]['src'], k))


def postpass(fn, line0, ui, ud, u2o):
    """load-op post-pass (Q1 (b), F6, cx13): per block, walked backwards, every eligible instruction takes a pick;
    a split of a memory operand gets the register of its own pick. Match each split against the differing listing
    scratch defs (same source line, our register) -> list (line, ours, orig, k = picks taken AFTER it in the block
    (walk order), the picks before it)."""
    out = []
    blk = []
    for e in fn['events'] + [dict(t='postblk')]:
        if e['t'] == 'postblk':
            for k, x in enumerate(blk):
                if x['split'] and x['reg']:
                    out.append((line0 + x['line'] if x['line'] else None, RN.get(x['reg']), k,
                                [RN.get(y['reg'], 'none') + ':' + rl.ins_text(y)[:24] for y in blk[:k]]))
            blk = []
        elif e['t'] == 'post':
            blk.append(e)
    diffs = [(ui[u[0]]['src'], u[1], u2o[u[0]][1]) for u in ud if u[0] in u2o and u2o[u[0]][1] != u[1]]
    hits = []
    for (ln, r, k, before) in out:
        for (sl, ur, orr) in diffs:
            if ur == r and (ln is None or sl == ln or ln == 0 or abs((sl or 0) - ln) <= 1):
                hits.append((sl, ur, orr, k, before))
    return hits


def run(addr, src=None, variant=None, show_all=False):
    unit, name, line, fn, ui, oi = collect(addr, src, variant)
    line0 = line
    ud, u2o, full = pair_listings(oi, ui)
    defs = local_defs(fn)
    map_defs(defs, ui, ud, u2o, line0)
    prepare(defs)
    del TAILS[:]
    tails(oi, ui, full)
    ndiff = sum(1 for u in ud if u[0] in u2o and u2o[u[0]][1] != u[1])
    nexp = sum(1 for x in defs if x['orig'] and x['orig'] != x['reg'])
    print('# 0x%x %s (%s): %d local temps, %d mapped to the original; listing scratch defs differing: %d, of them '
          'local-pass temps: %d' % (addr, name, unit, len(defs), sum(1 for x in defs if x['orig']), ndiff, nexp))
    events = simulate(defs)
    show(defs, line0, events, show_all)
    # gate: a differing listing scratch def that no mapped temp covers, on a source line where some local temp
    # stayed unmapped, may be a local temp we failed to map -> no NOT-LOCAL verdict from this run
    mapped_u = {x['ui'] for x in defs if x['ui'] is not None}
    unm_lines = {line0 + x['line'] for x in defs if x['ui'] is None and x['path'] != 'pre'}
    loose = [ui[u[0]]['src'] for u in ud if u[0] in u2o and u2o[u[0]][1] != u[1] and u[0] not in mapped_u
             and ui[u[0]]['src'] in unm_lines]
    if loose and not events:
        print('VERDICT: UNMAPPED: %d differing scratch defs (lines %s) sit on lines with unmapped local temps; '
              'verdict unreliable (check the line base / mapping)' % (len(loose), sorted(set(loose))))
        pp = postpass(fn, line0, ui, ud, u2o)
        if pp:
            for (sl, ur, orr, k, before) in pp:
                print('POST-PASS: split at line %s gets %s, the original %s; it is pick #%d from its block end (walked '
                      'backwards), picks before it: %s -> the original has another number of eligible instructions '
                      '(add sub and or xor cmp test push inc ...) after it in the block, or another block boundary / '
                      'liveness there' % (sl, ur, orr, k + 1, ', '.join(before) or 'none'))
            return dict(verdict='POST-PASS', post=pp, tails=list(TAILS), unit=unit, name=name, ndiff=ndiff)
        return dict(verdict='UNMAPPED', lines=sorted(set(loose)), tails=list(TAILS), unit=unit, name=name,
                    ntemps=len(defs), nmapped=sum(1 for x in defs if x['orig']), ndiff=ndiff)
    import localwhy_sim as S
    if not events and ndiff:
        pp = postpass(fn, line0, ui, ud, u2o)
        if pp:
            for (sl, ur, orr, k, before) in pp:
                print('POST-PASS: split at line %s gets %s, the original %s; it is pick #%d from its block end (walked '
                      'backwards), picks before it: %s -> the original has another number of eligible instructions '
                      '(add sub and or xor cmp test push inc ...) after it in the block, or another block boundary / '
                      'liveness there' % (sl, ur, orr, k + 1, ', '.join(before) or 'none'))
            print('VERDICT: POST-PASS')
            return dict(verdict='POST-PASS', post=pp, tails=list(TAILS), unit=unit, name=name, ndiff=ndiff)
    verdict(defs, events, line0, ndiff, fn['events'])
    r = dict(S.RESULT)
    r.update(tails=list(TAILS), unit=unit, name=name, ntemps=len(defs), nmapped=sum(1 for x in defs if x['orig']),
             ndiff=ndiff)
    return r


# (unit, addr) of deep1's local-pass closures (commit 5f107520): pre = LOCAL rot..., post = NO-SCRATCH-DIFF [M]
SELFTEST = [('occlusion.cpp', 0x4d3a60), ('cutscene.cpp', 0x47fa00), ('menuitems.cpp', 0x41ba30)]


def selftest(full=False):
    """re-derive deep1-local C1 (0x4d3a60 guard exit; --selftest-full also C7 0x47fa00 and C3 0x41ba30): on the
    pre-fix source (5f107520~1, rebuilt from git) the verdict is LOCAL rot+..., on the fixed source NO-SCRATCH-DIFF."""
    import contextlib
    import io
    import iltools_selftest as S
    why = S.need_orig_exe()
    if why:
        print('SELFTEST SKIP: ' + why)
        return 3
    rd = S.run_dir(HERE, 'localwhy')
    ok = True
    for unit, ad in (SELFTEST if full else SELFTEST[:1]):
        pre, post = S.pin(S.PIN_LOCAL, unit, rd, near='0x%x' % ad)
        got = []
        for side, src in (('pre', pre), ('post', post)):
            buf = io.StringIO()
            try:
                with contextlib.redirect_stdout(buf):
                    r = run(ad, src)
                got.append(r.get('verdict', '?'))
            except SystemExit as e:
                got.append('ERROR %s' % str(e)[:200])
        good = got[0].startswith('LOCAL rot') and got[1] == 'NO-SCRATCH-DIFF'
        ok = ok and good
        print('0x%x %s: pre %s | post %s : %s' % (ad, unit, got[0], got[1], 'OK' if good else 'FAIL'))
    if ok:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if ok else 'FAIL (kept %s)' % rd)
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--src', help='compile this file in place of the unit (same file name)')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'), help='fscore variant spec')
    ap.add_argument('--all', action='store_true', help='print every local temp, not only the window')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--selftest-full', action='store_true')
    a = ap.parse_args()
    if a.selftest or a.selftest_full:
        return selftest(a.selftest_full)
    if not a.addr:
        ap.print_help()
        return 2
    if a.src and not os.path.exists(a.src):
        sys.exit('localwhy: no file %s' % a.src)
    for ad in a.addr:
        run(int(ad, 16), a.src, a.variant, a.all)
    return 0


if __name__ == '__main__':
    sys.exit(main())
