#!/usr/bin/env python
"""regsplit.py - WHERE and WHY c2 splits live ranges in one function, by source line (worker spl1, 2026-12-01).

usage:
  python tools/regsplit.py src/unit.cpp --fn 0xADDR                 # block table, split rounds, trigger C events
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --line 318-357  # + the piece history of every range referenced there
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --who k4#1a4    # + the piece history of that variable
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --variant SPEC.py NAME   # same on a source variant (fscore format)
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --free          # batched mode: the free-register set of every block
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --memrefs       # where each piece WITHOUT a register is referenced
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --force 'k3#15e:pri=100' [--force ...]
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --poke 7523:edx+0xc=10010 [--force ...]
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --nb '17:+2' [--nb '9:-1:1-1' ...]
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --nbsweep [--nbdeltas -2,-1,1,2] [--jobs 4] [--top 25]
        # op71 BLOCK N_b FORCE (M1, REG-PRIORITY): in the REAL c2, block BLK's N_b (the number of distinct values
        # referenced there, the weight of every priority term of the block) is moved by D in every integer priority
        # round of the function (or rounds R0-R1). That is exactly what one more / one fewer value in that block does
        # to every OTHER range (the added value's own range is not modelled). --nbsweep tries every block of round 1
        # with every delta and ranks the forced scores: a block whose N_b force reaches (or nears) 100 names the place
        # where the original has more / fewer distinct values, i.e. the source lever (a named / forwarded temporary,
        # a constant, a cached member, a one-use local's placement: FWD-PRIO / SR-PRIO / COPY-AFTER-USE / H1).
        # --score-only prints only the FORCED SCORE line (the sweep's worker mode); --gate H,.. skips the logging
        # compile (function-start hit numbers, printed by the sweep).
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --cost '794:+1:0[@4-5]' [--cost ...]
        # op72 CONSTANT-WEB COST FORCE: every counted use of a constant (value 0 here) on source line 794 costs 1 more
        # in the priority pass (benefit += 2^depth; c2force action C on REFD/REFU), all integer rounds or R0-R1. Tests
        # "would this web / piece keep a register if that use counted" (G14: compare with int 0 and store to [reg]
        # cost 0, FUN_10725751). Pieces cut away at a split with only cost-0 uses are never inserted, so they cannot
        # be forced in the round after the split: force the round that splits them (notes/research/const_cost_recipe.md).
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --kret '794:1:0[@4-5][/pcg]' [--kret ...]
        # op73 COST-FUNCTION RETURN FORCE: FUN_10725751 (per-use constant cost) RETURNS 1 for every call on an
        # instruction of source line 794 with constant 0, at the chosen consumer sites: p = priority pass REFD/REFU
        # (@R0-R1 restricts these), c = copy benefit FUN_10722646 (splitter / coalescing side), g = G16 register sum
        # FUN_10738c8a (post-colouring revert). Default all three. Unlike --cost this changes what c2 computes, so the
        # cost seen by a split piece, by a copy's benefit and by the G16 verdict all move (c2force actions K / KR).
  python tools/regsplit.py src/unit.cpp --fn 0xADDR --klog [--kunmark 798[:0]]
        # op73: log every FUN_10725751 call of the function (KLOG line op site round const) and every 0x80 node mark it
        # sets (KMARK, 0x107257ce: the OTHER operand of a constant use, a variable node); --kunmark undoes the marks for
        # constant uses on that line. Measured on 0x430300: only the priority pass ever asks a compare's cost, and the
        # marks are on variable copies (`x = 0`), not on the constant's entry copies (those are flagged at creation,
        # 0x10724949 / 0x107249a4, so every entry copy is a CUT-AT-ENTRY-COPY candidate).
        # op32: --force 'k3#134:tie=30' rewrites the tie key (+0x40, hex as printed) = the definition-ordinal tie break.
        # op32: --force 'k4#a:drop=eax' removes eax from the range's available set at its round-1 insertion (a PICK force:
        # register preference / availability, not order).
        # op32 CHAINED FORCE: operand-order write at a comparator hit (tiepredict --poke syntax) + priority forces in
        # one compile (also regwhatif --poke: the allocator model then runs on the order-forced compile).
        # WHAT-IF in the REAL c2: the priority of that range (DESC or DESC/PRI as printed in PIECES) is overwritten in
        # the range record at its first list insertion of round 1 (logger tools/c2replay/c2force.c, write action
        # mcx+c), c2 then pops, starves and splits by itself; the trace below is of the forced compile and the
        # forced listing (u.asm) is kept. Later rounds recompute priorities: the edit moves round 1's pop order only.
        # PIECES still prints the priority logged before the write. Needs cl.exe on PATH once (source tools/env.sh)
        # to build c2force.exe.

One compile of the unit under the breakpoint logger (regprio's logger + the extra lines below); nothing in src/ is
written. It joins three logs that regprio --pieces / regwhatif keep apart:
  - the split record (regprio: starving commit, single scan / batched regions, cut markers, new pieces);
  - every counted reference of every range with its block and SOURCE LINE (regwhatif's REFD / REFU), so a block
    number, a cut and a piece can be read as lines of the function;
  - new here: split trigger C (FUN_10752624, notes/vc6_register_allocation.md "spl1 additions"): FOLD (the range's
    one definition is re-executed at every use; the range is deleted) and C-DEFER (its priority drops to one below
    the lowest operand range, so it is popped after them); and the batched mode's per-block free set
    (FUN_107216f1: registers & block +0x4c) with the region joins.

Reading the output
  BLOCKS      blk(depth)  lines  = the source lines of the counted references in that block (first priority round).
  SPLIT Rn    the commit that took some range's last register; mode SINGLE (< 3 ranges or < 100 blocks: each range
              scanned alone) or BATCHED (cut at the borders of block regions sharing a free register; a block with no
              free register gets every starved range cut INSIDE it = its references there become one-block pieces
              that reload from the home slot, and every definition elsewhere gets a store). Then per starved range:
              lines of its cut markers.
  FOLD / C-DEFER   trigger C events with the range's lines.
  PIECES      with --line / --who: one row per range record lifetime: round, blocks, lines, pri / ben, register or fate.
"""
import argparse
import re
import os
import shutil
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tiepredict as tp      # noqa: E402
import regprio as rp         # noqa: E402

ORIG_BP = os.environ.get('REGPRIO_BP', '')   # op71: the sweep's children add extra_bp() themselves
REFD = 0x1072508d            # priority pass, counted reference (def list): esi = range, eax = cost, edi = instruction
REFU = 0x107252fe            # same (use list): esi = range, edi = cost, [esp+0x14] = instruction
EV_FOLD = 0x1078ef6d         # FUN_10752624: all operand ranges coloured and every use can absorb the def: fold (esi)
EV_CDEFER = 0x10752690       # FUN_10752624: operand ranges not coloured yet: priority := edi (min operand pri - 1) (esi)
EV_BFREE = 0x10721877        # FUN_107216f1 batched loop: block ebx, set ebp = registers & block +0x4c
EV_JOIN = 0x1072182d         # FUN_107216f1: block ebx joins region edi
REGN = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 6: 'ebp', 7: 'esi', 8: 'edi'}
# rben1: the copy charges of FUN_10724b25 (benefit ledger, --ben)
EV_BEXIT = 0x10724d93        # exit pseudo-copy 0x164 USES the range: benefit -= eax (= cost x 2^depth); esi = range
EV_BENTRY = 0x10724f22       # entry pseudo-copy 0x163 DEFINES the range: benefit -= eax; esi = range, edi = instruction
COSTFN = 0x10725751          # op73: FUN_10725751 per-use constant cost (ecx = instruction, edx = symbol)
COSTFN_MARK = 0x107257ce     # op73: just after FUN_10725751 sets flag 0x80 on the other operand node (esi)
COSTFN_RET = (0x10725064, 0x107252d9, 0x1072268b, 0x1073923d)   # its callers' return addresses: REFD, REFU, copy benefit, G16
EV_BGATE = 0x10724dbf        # exit copy in a loop block (/Ot): eax = 0 -> NOT charged (symbol not in loop+0x38 set)


def extra_bp():
    cw = os.environ.get('REGSPLIT_COSTW', '')     # op72: C<line>:<d>[:<value>] constant cost force (--cost)
    kw = os.environ.get('REGSPLIT_KRETW', '')     # op73: K<line>:<ret>[:<value>][@R][/pcg] cost-function return force
    kl = os.environ.get('REGSPLIT_KLOG', '')      # op73: ' KL' (log every cost call) / KM marks (+ undo lines)
    kb = (['%x%s%s' % (COSTFN, kw, ' KL' if kl else '')] + ['%x KR' % ra for ra in COSTFN_RET]) if (kw or kl) else []
    if kl:
        kb.append('%x KM %s' % (COSTFN_MARK, os.environ.get('REGSPLIT_KUNMARK', '')))
    return ';'.join(kb + ['%x esp+0x24:1 edi+0x10:1' % REFD + cw,
                     '%x esp+0x24:1 [esp+0x14]+0x10:1' % REFU + cw,
                     '%x esp+0x24:1 [esp+0x14]+0x10:1' % EV_BEXIT,
                     '%x esp+0x24:1 edi+0x10:1' % EV_BENTRY,
                     '%x esp+0x24:1 [esp+0x14]+0x10:1' % EV_BGATE,
                     '%x esi+0x1c:1' % EV_FOLD,
                     '%x esi+0x1c:1' % EV_CDEFER,
                     '%x ebx+0x6c:1 [ebp+0]+0:3' % EV_BFREE,
                     '%x ebx+0x6c:1' % EV_JOIN])


def regset(ch):
    if len(ch) > 2 and ch[0] == 0:
        return [REGN[b] for b in sorted(REGN) if ch[2] >> b & 1]
    return []


FIND_AVAIL = [None]


def find_insert(tmp, filt, want):
    """First list insertion of the range DESC[/PRI] in the function -> (hit number, record address, priority)."""
    desc, _, wpri = want.partition('/')
    cur = '?'
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 3 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'
            continue
        if addr != rp.LIST_INSERT or (filt and not tp.fn_match(filt, cur)) or len(ds) < 3 or len(ds[0]) < 17:
            continue
        rg, sy, cv = ds[:3]
        kind = (sy[1] & 0xff) if len(sy) > 1 else -1
        d = rp.range_desc(sy, cv)
        m = re.search(r'ecx=([0-9a-fA-F]+)', parts[0])
        if d == desc and m and (not wpri or int(wpri) == rp.s32(rg[3])):
            av = ds[5] if len(ds) > 5 else []
            FIND_AVAIL[0] = av[2] if len(av) > 2 and av[0] == 0 else None    # op32: logged available-register mask
            return int(head[2].lstrip('#')), int(m.group(1), 16), rp.s32(rg[3])
    sys.exit('regsplit: no list insertion of %s in the function' % want)


def second_parse(tmp, filt):
    """-> dict(blocks={round: [(blk, depth)]}, refs={(round, key): [(blk, line, kind)]}, cev=[..], bfree=[..])"""
    cur = '?'
    rnd = 0
    base = 0
    pend = []
    lpend = []
    ledger = defaultdict(list)
    nblk = defaultdict(list)
    refs = defaultdict(list)
    cev = []          # (round, 'FOLD' / 'C-DEFER', id, newpri)
    bhits = []        # (round, blk, breakpoint hit number, [regs]) of every EV_BFREE (fr1, --nofree)
    bfree = []        # (round, seq of ('free', blk, [regs]) / ('join', blk, region))
    active = False
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'
            continue
        if filt and not tp.fn_match(filt, cur):
            continue
        regs = dict(x.split('=') for x in head[3:] if '=' in x)
        if addr == rp.PRIO_ENTRY:
            active = int(regs.get('edx', '1'), 16) == 0
            if active:
                rnd += 1
                if len(ds) > 1 and ds[1]:
                    base = ds[1][0]
            pend = []
            lpend = []
        elif addr in (REFD, REFU) and active:
            key = regs.get('esi', '?').lstrip('0')
            ln = ds[1][0] & 0xffff if len(ds) > 1 and ds[1] else 0
            w = ds[0][0] if ds and ds[0] else 1
            cost = int(regs.get('eax' if addr == REFD else 'edi', '0'), 16)
            pend.append((key, ln, 'def' if addr == REFD else 'use'))
            lpend.append((key, ln, 'def' if addr == REFD else 'use', cost * w))
        elif addr in (EV_BEXIT, EV_BENTRY) and active:
            key = regs.get('esi', '?').lstrip('0')
            ln = ds[1][0] & 0xffff if len(ds) > 1 and ds[1] else 0
            lpend.append((key, ln, 'EXIT-COPY' if addr == EV_BEXIT else 'ENTRY-COPY',
                          -rp.s32(int(regs.get('eax', '0'), 16))))
        elif addr == EV_BGATE and active and int(regs.get('eax', '1'), 16) == 0:
            key = regs.get('esi', '?').lstrip('0')
            ln = ds[1][0] & 0xffff if len(ds) > 1 and ds[1] else 0
            lpend.append((key, ln, 'exit-copy(loop gate: free)', 0))
        elif addr == rp.PRIO_NB and active:
            bw = ds[0][0] if ds and ds[0] else 0
            nblk[rnd].append((bw & 0xffff, bw >> 16))
            for key, ln, kd in pend:
                refs[(rnd, key)].append((bw & 0xffff, ln, kd))
            for key, ln, kd, ch in lpend:
                ledger[(rnd, key)].append((bw & 0xffff, bw >> 16, ln, kd, ch))
            pend = []
            lpend = []
        elif addr == EV_FOLD and ds and ds[0]:
            cev.append((rnd, 'FOLD', ds[0][0], None))
        elif addr == EV_CDEFER and ds and ds[0]:
            cev.append((rnd, 'C-DEFER', ds[0][0], rp.s32(int(regs.get('edi', '0'), 16))))
        elif addr == EV_BFREE and len(ds) > 1 and ds[0]:
            bfree.append((rnd, 'free', ds[0][0] & 0xffff, regset(ds[1])))
            bhits.append((rnd, ds[0][0] & 0xffff, int(re.sub(r'\D', '', head[2]) or 0), regset(ds[1])))
        elif addr == EV_JOIN and ds and ds[0]:
            bfree.append((rnd, 'join', ds[0][0] & 0xffff, int(regs.get('edi', '0'), 16)))
    return dict(blocks=nblk, refs=refs, cev=cev, bfree=bfree, base=base, bhits=bhits, ledger=ledger)


def span(lines):
    ls = sorted(set(l for l in lines if l))
    if not ls:
        return '-'
    out, a, b = [], ls[0], ls[0]
    for l in ls[1:]:
        if l == b + 1:
            b = l
        else:
            out.append((a, b))
            a = b = l
    out.append((a, b))
    return ','.join('%d' % x if x == y else '%d-%d' % (x, y) for x, y in out)


def line_offset(sec, unit, fn):
    """op72: absolute = logged + offset; the function's parameters are referenced at its `{` line (as main())."""
    first = sec['blocks'].get(1, [(0, 0)])[0][0]
    fl = [l for (r, k), lst in sec['refs'].items() if r == 1 for b, l, kd in lst if b == first and l]
    if not fl:
        return 0
    src = open(unit, encoding='latin-1').read().splitlines()
    for i, l in enumerate(src):
        if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+%s\b' % fn, l, re.I):
            for j in range(i + 1, min(i + 12, len(src))):
                if '{' in src[j]:
                    return (j + 1) - min(fl)
            break
    return 0


def fn_start_hits(tmp, filt):
    """op71: hit numbers of the per-function compile start (tp.FN_START) that belong to the function."""
    out = []
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 3 or head[0] != 'BP' or int(head[1], 16) != tp.FN_START:
            continue
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if tp.fn_match(filt, tp.dstr(ds[0]) if ds else '?'):
            out.append(int(head[2].lstrip('#')))
    return out


def obj_score(obj, unit, fn):
    try:
        import contextlib
        import io
        import objscore
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            return objscore.score(obj, unit, [int(fn, 16)])
    except Exception:   # pylint: disable=broad-except
        return None


def nbsweep(a, filt):
    """op71: force every round-1 block's N_b by each delta in the real c2; rank the forced scores."""
    import subprocess
    from concurrent.futures import ThreadPoolExecutor
    tmp0 = rp.compile_unit(a.unit, a.variant)
    gates = fn_start_hits(tmp0, filt)
    res = rp.parse(tmp0, filt)
    sec = second_parse(tmp0, filt)
    base = obj_score(os.path.join(tmp0, 'u.obj'), a.unit, a.fn)
    shutil.rmtree(tmp0, ignore_errors=True)
    if not gates or not res['rounds']:
        sys.exit('--nbsweep: function not found in the log')
    r1 = res['rounds'][0]['blocks']                       # (blk, depth, w, N_b) in pass order
    lines = defaultdict(set)
    for (rnd, key), lst in sec['refs'].items():
        if rnd == 1:
            for b, l, kd in lst:
                if l:
                    lines[b].add(l)
    off = 0                       # calibrate logged lines on the function brace, as main() does
    first = sec['blocks'].get(1, [(0, 0)])[0][0]
    fl = [l for (r, k), lst in sec['refs'].items() if r == 1 for b, l, kd in lst if b == first and l]
    if fl:
        src = open(a.unit, encoding='latin-1').read().splitlines()
        for i, l in enumerate(src):
            if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+%s\b' % a.fn, l, re.I):
                for j in range(i + 1, min(i + 12, len(src))):
                    if '{' in src[j]:
                        off = (j + 1) - min(fl)
                        break
                break
    lines = {b: {l + off for l in ls} for b, ls in lines.items()}
    deltas = [int(x) for x in a.nbdeltas.split(',') if x.strip()]
    want = {int(x) for x in a.nbblocks.split(',') if x.strip()}
    blocks = [b for b in r1 if not want or b[0] in want]
    bs = base[0][1] if base and base[0][1] is not None else None
    sys.stdout.flush()
    print('# NBSWEEP %s %s: %d blocks x %d deltas, function starts at hit %s, unforced %s' % (
        a.unit, a.fn, len(blocks), len(deltas), ','.join(map(str, gates)),
        'n/a' if bs is None else '%.2f%%' % (100 * bs)))
    print('# source lines calibrated on the function brace (offset %+d)%s' % (off, ('; fixed base force ' + ' '.join(a.nb)) if a.nb else ''))
    jobs = [(b, d) for b in blocks for d in deltas if b[3] + d >= 0]
    import contextlib
    import io
    import threading
    import fscore as fs
    with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
        bdir = os.path.abspath(os.path.join(fs.ROOT, os.environ.get('LR2_BUILD', 'build')))
        fs.ensure_pairing_hook()
        scorer = fs.Scoring(fs.snapshot(bdir))
    slock = threading.Lock()
    addr = int(a.fn, 16)

    def run(job, extra=()):
        (blk, dep, w, nb), d = job
        cmd = [sys.executable, os.path.abspath(__file__), a.unit, '--fn', a.fn, '--nb', '%d:%d' % (blk, d),
               '--gate', ','.join(map(str, gates)), '--obj-only']
        for (b2, _, _, _), d2 in extra:
            cmd += ["--nb", "%d:%d" % (b2, d2)]
        for spec in a.nb:      # op71: --nb with --nbsweep = a fixed base force under every job (greedy next level)
            cmd += ["--nb", spec]
        if a.variant:
            cmd += ['--variant'] + list(a.variant)
        try:
            env = dict(os.environ, REGPRIO_BP=ORIG_BP)
            out = subprocess.run(cmd, capture_output=True, text=True, timeout=300, env=env).stdout
        except subprocess.TimeoutExpired:
            return job, None, 0
        m = re.search(r'# OBJ (.+) writes (\d+)', out)
        if not m:
            return job, None, 0
        obj = m.group(1).strip()
        try:
            with slock, contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
                r = scorer.score(addr, os.path.basename(a.unit), obj)
        finally:
            shutil.rmtree(os.path.dirname(obj), ignore_errors=True)
        sc = 100 * r['ratio'] if r and r.get('ratio') is not None else None
        return job, sc, int(m.group(2))

    rows = []
    with ThreadPoolExecutor(max(1, a.jobs)) as ex:
        for job, sc, nw in ex.map(run, jobs):
            rows.append((job, sc, nw))
            sys.stderr.write("# %d/%d blk %d %+d %s\n" % (len(rows), len(jobs), job[0][0], job[1], "n/a" if sc is None else "%.2f" % sc))
            sys.stderr.flush()
    rows.sort(key=lambda r: -(r[1] if r[1] is not None else -1))
    print('%-6s %-5s %-4s %-6s %-8s %-6s %s' % ('blk', 'depth', 'N_b', 'delta', 'score', 'gain', 'logged lines'))
    for ((blk, dep, w, nb), d), sc, nw in rows[:a.top]:
        ls = sorted(lines.get(blk, ()))
        span_ = '%d-%d' % (ls[0], ls[-1]) if ls else '-'
        print('%-6d %-5d %-4d %+-6d %-8s %-6s %s%s' % (
            blk, dep, nb, d, 'n/a' if sc is None else '%.2f' % sc,
            '' if sc is None or bs is None else '%+.2f' % (sc - 100 * bs), span_, '' if nw else '  (no write!)'))
    if a.nbpairs:       # op71: every pair of the top-N singles (different blocks), one forced compile each
        top = [r[0] for r in rows if r[1] is not None][:a.nbpairs]
        pairs = [(top[i], top[j]) for i in range(len(top)) for j in range(i + 1, len(top)) if top[i][0][0] != top[j][0][0]]
        print('# NBPAIRS: %d pairs of the top %d singles' % (len(pairs), len(top)))
        with ThreadPoolExecutor(max(1, a.jobs)) as ex:
            prow = list(ex.map(lambda pr: (pr, run(pr[0], [pr[1]])[1]), pairs))
        prow.sort(key=lambda r: -(r[1] if r[1] is not None else -1))
        for (j1, j2), sc in prow[:a.top]:
            print('PAIR %d:%+d %d:%+d  %s  %s' % (j1[0][0], j1[1], j2[0][0], j2[1], 'n/a' if sc is None else '%.2f' % sc,
                                                '' if sc is None or bs is None else '%+.2f' % (sc - 100 * bs)))
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--line', help='A-B: piece history of every range with a counted reference in these lines')
    ap.add_argument('--who', action='append', default=[], help='piece history of ranges whose description contains this')
    ap.add_argument('--free', action='store_true', help='batched mode: print every block free set and region join')
    ap.add_argument('--memrefs', action='store_true', help='reference lines of pieces that end without a register')
    ap.add_argument('--no-blocks', action='store_true')
    ap.add_argument('--ben', action='store_true',
                    help='rben1: per piece, the benefit ledger of its insertion round: every counted reference '
                         '(+cost x 2^depth) and every entry / exit pseudo-copy charge (-cost x 2^depth), by block and '
                         'line; exit copies in a loop block whose symbol is not in the loop set are free (logged 0)')
    ap.add_argument('--force', action='append', default=[], metavar='DESC[/PRI]:pri=N|ben=N|tie=HEX|drop=REG[+REG]|only=REG[+REG]',
                    help='WHAT-IF in the real c2: write this priority into the range record at its first list '
                         'insertion (round 1), then trace the splits c2 really makes; the listing is kept. Several '
                         '--force: each is looked up in the log forced so far, so give them in round order')
    ap.add_argument('--poke', action='append', default=[], metavar='HIT:REG+OFF=HEX',
                    help='op32 chained force: also write an operand rank key at comparator hit HIT (tools/tiepredict.py '
                         '--poke syntax) in the same compile, so an operand-order force and --force priorities combine')
    ap.add_argument('--nofree', action='append', default=[], metavar='BLK:ROUND',
                    help='WHAT-IF in the real c2 (fr1): in the batched split logged in priority round ROUND, block BLK '
                         'is given NO free register (the free set tested at 0x10721877 is emptied), so every starved '
                         'range live there is cut INSIDE it (FUN_1074d3c2): its references there become one-block '
                         'reload pieces. ROUND = the Rn of the SPLIT line; BLK:* = the first batch that visits BLK')
    ap.add_argument('--nb', action='append', default=[], metavar='BLK:+-D[:R0-R1]',
                    help='op71 WHAT-IF in the real c2: block BLK\'s N_b moved by D in every integer priority round of '
                         'the function (or rounds R0..R1, numbered as regprio prints them)')
    ap.add_argument('--cost', action='append', default=[], metavar='LINE:+-D[:VALUE][@R0[-R1]]',
                    help='op72 CONSTANT-WEB FORCE in the real c2: every counted use of a constant (of VALUE if given) '
                         'on source line LINE costs D more in every integer priority round (benefit += D x 2^depth); '
                         'G14 / DIST-REF-PER-USE-COST: a compare with 0 or a store to [reg] costs 0, a use whose other '
                         'operand is direct costs 1. Tests "would the web keep a register if this use counted"')
    ap.add_argument('--nbsweep', action='store_true',
                    help='op71: every round-1 block x every --nbdeltas value, one forced compile each; ranked table')
    ap.add_argument('--nbdeltas', default='-2,-1,1,2')
    ap.add_argument('--nbblocks', default='', help='comma list: sweep only these blocks')
    ap.add_argument('--jobs', type=int, default=4, help='--nbsweep: parallel compiles (wrap the call in '
                                                         'tools/slots.sh run build 8 --weight JOBS -- ...)')
    ap.add_argument('--top', type=int, default=25)
    ap.add_argument('--nbpairs', type=int, default=0, help='op71 --nbsweep: then every pair of the top-N singles')
    ap.add_argument('--kret', action='append', default=[], metavar='LINE:RET[:VALUE][@R0[-R1]][/pcg]',
                    help='op73: FUN_10725751 returns RET for constant uses on source line LINE (sites p/c/g, see top)')
    ap.add_argument('--klog', action='store_true',
                    help='op73: log every FUN_10725751 call of the function (KLOG) and every 0x80 mark it sets (KMARK)')
    ap.add_argument('--kunmark', action='append', default=[], metavar='LINE[:VALUE]',
                    help='op73: undo the 0x80 mark FUN_10725751 sets for constant uses on LINE (implies --klog)')
    ap.add_argument('--commits', action='store_true',
                    help="op73: also print regprio's COMMIT timeline (register scores) of the same (forced) compile")
    ap.add_argument('--gate', default='', help='op71: function-start hit numbers (skips the logging compile of --nb)')
    ap.add_argument('--score-only', action='store_true', help='op71: print only the FORCED SCORE line')
    ap.add_argument('--obj-only', action='store_true', help='op71: compile the forced object, print its path, keep it')
    a = ap.parse_args()
    if a.poke:
        os.environ['REGPRIO_POKE'] = ','.join(a.poke)
    bp0 = os.environ.get('REGPRIO_BP', '')
    os.environ['REGPRIO_BP'] = (bp0 + ';' + extra_bp()).strip(';')
    filt = tp.fn_filter(os.path.abspath(a.unit), a.fn)
    if a.kunmark:
        a.klog = True
    if a.cost or a.kret or a.klog:   # op72/op73: gate on the function's compile starts, count rounds, write the C / K actions
        tmp0 = rp.compile_unit(a.unit, a.variant)
        gates = a.gate or ','.join(str(h) for h in fn_start_hits(tmp0, filt))
        off = line_offset(second_parse(tmp0, filt), a.unit, a.fn)
        shutil.rmtree(tmp0, ignore_errors=True)
        if not gates:
            sys.exit('--cost/--kret: no compile start of the function in the log')
        kacts = []
        for spec in a.kret:
            body, _, site = spec.partition('/')
            body, _, rr = body.partition('@')       # LINE:RET[:VALUE][@R0[-R1]][/pcg]
            p = body.split(':')
            kacts.append(' K%d:%d%s%s%s' % (int(p[0]) - off, int(p[1]), (':%d' % int(p[2])) if len(p) > 2 else '',
                                            ('@' + rr) if rr else '', ('/' + site) if site else ''))
        os.environ['REGSPLIT_KRETW'] = ''.join(kacts)
        if a.klog:
            os.environ['REGSPLIT_KLOG'] = '1'
            os.environ['REGSPLIT_KUNMARK'] = ' '.join('KM%d%s' % (int(u.split(':')[0]) - off, (':' + u.split(':')[1]) if ':' in u else '')
                                                      for u in a.kunmark)
        acts = []
        for spec in a.cost:
            body, _, rr = spec.partition('@')       # LINE:D[:VALUE][@R0[-R1]]
            p = body.split(':')
            acts.append(' C%d:%d%s%s' % (int(p[0]) - off, int(p[1]), (':%d' % int(p[2])) if len(p) > 2 else '',
                                         ('@' + rr) if rr else ''))
        os.environ['REGSPLIT_COSTW'] = ''.join(acts)
        os.environ['REGPRIO_BP'] = (bp0 + ';' + extra_bp()).strip(';')
        os.environ['REGPRIO_FNS'] = ''.join(' A%s' % h for h in gates.split(','))
        os.environ['REGPRIO_PE'] = ' R'
        os.environ['REGPRIO_DBG'] = 'force'
        os.environ['REGPRIO_KEEP'] = '1'
        if not a.score_only:
            print('# COST FORCE %s (relative%s; function starts at hit %s)' % (' '.join(a.cost + a.kret), ''.join(acts + kacts), gates))
    if a.nbsweep:
        return nbsweep(a, filt)
    if a.nb:
        gates = a.gate
        if not gates:
            tmp0 = rp.compile_unit(a.unit, a.variant)
            gates = ','.join(str(h) for h in fn_start_hits(tmp0, filt))
            shutil.rmtree(tmp0, ignore_errors=True)
        if not gates:
            sys.exit('--nb: no compile start of the function in the log')
        os.environ['REGPRIO_FNS'] = ''.join(' A%s' % h for h in gates.split(','))
        os.environ['REGPRIO_PE'] = ' R'
        os.environ['REGPRIO_NBW'] = ''.join(' N%s' % s.replace('+', '') for s in a.nb)
        os.environ['REGPRIO_DBG'] = 'force'
        os.environ['REGPRIO_KEEP'] = '1'
        if not a.score_only:
            print('# NB FORCE %s (function starts at hit %s)' % (' '.join(a.nb), gates))
    if a.nofree:
        tmp0 = rp.compile_unit(a.unit, a.variant)
        sec0 = second_parse(tmp0, filt)
        shutil.rmtree(tmp0, ignore_errors=True)
        acts = []
        for spec in a.nofree:
            b, _, r = spec.partition(':')
            cand = [h for h in sec0['bhits'] if h[1] == int(b) and (r in ('', '*') or h[0] == int(r))]
            if not cand:
                sys.exit('--nofree %s: block not visited by a batched split in that round (rounds with it: %s)' %
                         (spec, sorted({h[0] for h in sec0['bhits'] if h[1] == int(b)})))
            rnd0, blk0, hit0, regs0 = cand[0]
            acts.append(' w%d:mbp+0=0' % hit0)
            print('# NOFREE blk %d round %d: free set {%s} -> NONE (0x%x hit %d)' %
                  (blk0, rnd0, ','.join(regs0), EV_BFREE, hit0))
        os.environ['REGSPLIT_BFREE_W'] = ''.join(acts)
        os.environ['REGPRIO_BP'] = (os.environ.get('REGPRIO_BP', '').replace(
            '%x ebx+0x6c:1 [ebp+0]+0:3' % EV_BFREE, '%x ebx+0x6c:1 [ebp+0]+0:3' % EV_BFREE + ''.join(acts)))
        os.environ['REGPRIO_DBG'] = 'force'
        os.environ['REGPRIO_KEEP'] = '1'
    if a.force:
        tmp0 = rp.compile_unit(a.unit, a.variant)
        acts = []
        for f in a.force:
            if acts:    # op273: an earlier force shifts the later insertions, so find this one in the log forced so far
                shutil.rmtree(tmp0, ignore_errors=True)
                os.environ['REGPRIO_LI'] = ''.join(acts)
                os.environ['REGPRIO_DBG'] = 'force'
                os.environ['REGPRIO_KEEP'] = '1'
                tmp0 = rp.compile_unit(a.unit, a.variant)
            if ':drop=' in f or ':only=' in f:   # op32: edit the range's available set at its insertion (pick force)
                only = ':only=' in f
                want, _, regs = f.partition(':only=' if only else ':drop=')
                hit, rec, old = find_insert(tmp0, filt, want)
                if FIND_AVAIL[0] is None:
                    sys.exit('--force %s: available set not logged at that insertion' % f)
                num = {v: k for k, v in REGN.items()}
                mask = FIND_AVAIL[0]
                if only:      # keep only these registers (bits outside the register numbers are kept as logged)
                    for b, r in REGN.items():
                        if r not in regs.split('+'):
                            mask &= ~(1 << b)
                else:
                    for r in regs.split('+'):
                        mask &= ~(1 << num[r])
                acts.append(' w%d:pcx+20+0+8=%x' % (hit, mask))
                print('# FORCE %s: available {%s} -> {%s} (list insertion hit %d, record %x)' % (
                    want, ','.join(regset([0, 0, FIND_AVAIL[0]])), ','.join(regset([0, 0, mask])), hit, rec))
                continue
            field, off, sep = (('benefit', '3c', ':ben=') if ':ben=' in f else
                               ('tie key', '40', ':tie=') if ':tie=' in f else ('priority', 'c', ':pri='))   # op32: tie=
            want, _, val = f.partition(sep)
            if field == 'tie key':
                val = str(int(val, 16))     # tie keys are printed in hex by regwhatif / regprio
            hit, rec, old = find_insert(tmp0, filt, want)
            acts.append(' w%d:mcx+%s=%x' % (hit, off, int(val) & 0xffffffff))
            print('# FORCE %s: %s (pri %d) -> %s (list insertion hit %d, record %x)' % (want, field, old, val, hit, rec))
        shutil.rmtree(tmp0, ignore_errors=True)
        os.environ['REGPRIO_LI'] = ''.join(acts)
        os.environ['REGPRIO_DBG'] = 'force'
        os.environ['REGPRIO_KEEP'] = '1'
    if a.poke:
        os.environ['REGPRIO_KEEP'] = '1'
    tmp = rp.compile_unit(a.unit, a.variant)
    if a.force or a.nofree or a.poke or a.nb or a.cost or a.kret or a.klog:
        wr = [l.strip() for l in open(os.path.join(tmp, 'log.txt'), encoding='latin-1') if l.startswith('WRITE')]
        if not a.score_only:
            print('# %d write(s) done: %s' % (len(wr), '; '.join(wr) if len(wr) < 12 else
                                              '; '.join(wr[:12]) + ' ...'))
            print('# forced listing: %s' % os.path.join(tmp, 'u.asm'))
        if a.obj_only:          # op71: the sweep's parent scores the object (one scorer for all runs)
            print('# OBJ %s writes %d' % (os.path.join(tmp, 'u.obj'), len(wr)))
            return
        if re.match(r'^0x[0-9a-fA-F]+$', a.fn):     # fr1: the forced object's score, as cmp.sh would print it
            sr = obj_score(os.path.join(tmp, 'u.obj'), a.unit, a.fn)
            if sr is None:
                print('# forced score unavailable')
            for ad, r, b, _ in sr or []:
                print('# FORCED SCORE 0x%x %s (build %s) writes %d' % (
                    ad, 'n/a' if r is None else '%.2f%%' % (100 * r), 'n/a' if b is None else '%.2f%%' % (100 * b),
                    len(wr)))
        if a.score_only:
            shutil.rmtree(tmp, ignore_errors=True)
            return
    res = rp.parse(tmp, filt)
    if a.commits:       # op73: regprio's COMMIT timeline (scores edi/ebx/ebp) of the (forced) compile
        rp.report(res, argparse.Namespace(all=True, blk=[], commits=True, const=[], fn=a.fn, nb=False, pieces=False,
                                          quiet=False, round=1, scan=False, who=[], unit=a.unit, variant=a.variant))
    sec = second_parse(tmp, filt)
    if not os.environ.get('REGPRIO_KEEP'):
        shutil.rmtree(tmp, ignore_errors=True)
    tl, objs = res['tl'], res['objs']
    # line calibration: the logged numbers are relative; the function's parameters are referenced at its `{` line
    off = 0
    first = sec['blocks'].get(1, [(0, 0)])[0][0]
    fl = [l for (r, k), lst in sec['refs'].items() if r == 1 for b, l, kd in lst if b == first and l]
    if re.match(r'^0x[0-9a-fA-F]+$', a.fn) and fl:
        src = open(a.unit, encoding='latin-1').read().splitlines()
        for i, l in enumerate(src):
            if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+%s\b' % a.fn, l, re.I):
                for j in range(i + 1, min(i + 12, len(src))):
                    if '{' in src[j]:
                        off = (j + 1) - min(fl)
                        break
                break
    for key in list(sec['refs']):
        sec['refs'][key] = [(b, l + off if l else 0, kd) for b, l, kd in sec['refs'][key]]
    mark_fix = off - sec['base']
    print('# line offset %+d (logged lines are relative; calibrated on the function brace)' % off)

    # lines of each object: union over the rounds in which its record carried it
    olines = defaultdict(list)          # obj n -> [(round, blk, line, kind)]
    for o in objs:
        for ins in o['ins']:
            for blk, ln, kd in sec['refs'].get((ins['round'], o['key']), []):
                olines[o['n']].append((ins['round'], blk, ln, kd))

    def lines_of(o, rnd=None):
        return span(l for r, b, l, k in olines[o['n']] if rnd is None or r == rnd)

    def name(o, i=None):
        if o is None:
            return 'id=%x ?' % (i or 0)
        return '#%d id=%x %s [%s]' % (o['n'], o['id'] or 0, o['desc'], lines_of(o))

    print('# %s: %d priority rounds, %d range records' % (res['name'], len(sec['blocks']), len(objs)))
    if not a.no_blocks:
        bl = defaultdict(list)
        for (r, key), lst in sec['refs'].items():
            if r == 1:
                for blk, ln, kd in lst:
                    bl[blk].append(ln)
        print('BLOCKS (round 1): blk(depth) lines')
        row = []
        for blk, d in sec['blocks'].get(1, []):
            row.append('%d(d%d) %s' % (blk, d, span(bl.get(blk, []))))
            if len(row) == 6:
                print('  ' + '   '.join(row))
                row = []
        if row:
            print('  ' + '   '.join(row))

    # split rounds
    rnd = 0
    lastcom = None
    cur = None
    splits = []
    for e in tl:
        if e[0] == 'round':
            rnd = e[1]
        elif e[0] == 'com':
            lastcom = (e[1], e[2])
        elif e[0] == 'batch':
            cur = dict(round=rnd, com=lastcom, starved=list(zip(e[1], e[2])), nofree=defaultdict(set), marks=defaultdict(list),
                       evs=[])
            splits.append(cur)
        elif e[0] == 'nofree' and cur is not None:
            cur['nofree'][e[2]].add(e[3])
        elif e[0] == 'mark' and cur is not None:
            cur['marks'][e[4]].append(e[2] + mark_fix if e[2] else 0)
        elif e[0] == 'ev' and e[1] in (rp.EV_CUTALL, rp.EV_CUTENTRY, rp.EV_LOCAL, rp.EV_NOREG):
            print('R%-2d %s %s' % (rnd, rp.EV_NAMES[e[1]], name(e[2], e[3])))
    byid_round = {}
    for o in objs:
        for ins in o['ins']:
            byid_round[(ins['round'], o['id'])] = o
    for s in splits:
        o, reg = s['com'] if s['com'] else (None, None)
        nblocks = len(sec['blocks'].get(1, []))
        mode = 'BATCHED' if len(s['starved']) >= 3 and nblocks >= 100 else 'SINGLE'
        print('SPLIT R%d: commit %s -> %s starves %d range(s), %s' % (
            s['round'], name(o), REGN.get(reg, reg), len(s['starved']), mode))
        if s['nofree']:
            print('    blocks with NO free register (every starved range live there is cut inside): %s' % ' '.join(
                '%d' % b for b in sorted(s['nofree'])))
        for so, sid in s['starved']:
            mk = s['marks'].get(sid, [])
            print('    starved %-44s cuts before lines: %s' % (name(so, sid), span(mk) if mk else 'none logged'))
        if a.free:
            for r, kind, blk, v in sec['bfree']:
                if r == s['round']:
                    print('      blk %3d %s' % (blk, ('free ' + (','.join(v) or 'NONE')) if kind == 'free' else 'joins region %d' % v))
    for r, kind, rid, pri in sec['cev']:
        o = byid_round.get((r, rid))
        print('R%-2d %s %s%s' % (r, kind, name(o, rid), '' if pri is None else '  new pri %d' % pri))

    # piece history
    want = []
    lo = hi = None
    if a.line:
        lo, _, hi = a.line.partition('-')
        lo, hi = int(lo), int(hi or lo)

    def root(o):
        while o['parent'] is not None:
            o = o['parent']
        return o
    roots = []
    for o in objs:
        hit = any(w in o['desc'] or w == '#%d' % o['n'] for w in a.who)
        if lo is not None and any(lo <= l <= hi for r, b, l, k in olines[o['n']]):
            hit = True
        if hit and root(o) not in roots:
            roots.append(root(o))

    def show(o, depth):
        ins = o['ins'][-1] if o['ins'] else None
        fate = o['reg'] and REGN.get(o['reg'], o['reg']) or ','.join('%s@R%d' % (f, r) for r, f in o['fate'][-2:]) or 'no register'
        print('  %s#%d id=%x %-10s %-14s %s lines %s  -> %s%s' % (
            '  ' * depth, o['n'], o['id'] or 0, o['desc'], ('(' + o['how'] + ')') if o['how'] else '',
            ('R%d blk %d..%d pri %d ben %d refs %d' % (ins['round'], ins['b0'], ins['b1'], ins['pri'], ins['ben'],
                                                      ins['refs'])) if ins else 'never inserted',
            lines_of(o), fate, ' (split again)' if o['kids'] else ''))
        if a.ben and ins:
            led = sec['ledger'].get((ins['round'], o['key']), [])
            tot = sum(ch for b, d, l, k, ch in led)
            print('  %s    BEN LEDGER R%d (sum %d%s): %s' % (
                '  ' * depth, ins['round'], tot, '' if tot == ins['ben'] else ', logged ben %d' % ins['ben'],
                '; '.join('blk%d(d%d) L%s %s %+d' % (b, d, (l + off) if l else '?', k, ch) for b, d, l, k, ch in led)))
        for k in o['kids']:
            show(k, depth + 1)
    if roots:
        print('PIECES')
        for o in roots:
            show(o, 0)
    if a.memrefs:
        print('PIECES WITHOUT A REGISTER (leaf, referenced): lines = reloads / stores through the home slot')
        for o in objs:
            if not o['kids'] and not o['reg'] and olines[o['n']] and not o['desc'].startswith('const'):
                print('  #%d id=%x %s lines %s' % (o['n'], o['id'] or 0, o['desc'], lines_of(o)))


if __name__ == '__main__':
    main()
