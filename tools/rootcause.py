#!/usr/bin/env python
"""rootcause.py - the ROOT-CAUSE map of a function's residue: the first diverging decision in COMPILE ORDER (root1).
  python tools/rootcause.py 0xADDR [...] [-v] [--live]      # one block per function
  python tools/rootcause.py --census [--out FILE.md] [--live] [--tsv FILE] [--json FILE]  # every census.json row
  python tools/rootcause.py --selftest                      # stage rules on fixed instruction pairs
  (~25 s for all 243 rows: no compiles unless --live; --json dumps every residue item with its stage)
  python tools/rootcause.py --list FILE [...]               # addresses from a file (first 0x... per line)
Reads the last build (run tools/cmp.sh first) through the fscore scorer, exactly like shapeclass.py, and gives every
differing instruction (or aligned pair) ONE compile stage, in c2's order:
  IL       front end / IL shape: instructions differ beyond registers and slots (call / argument order, inline vs call,
           width, constants, x87 operands, control flow), an aligned pair moved across a call / branch (schedwhy
           CROSS-BARRIER, cached), or an ilsolve IL edit that raises the function
  REG      global register allocation: same instruction with other registers (not a pure eax/ecx/edx rotation), a
           push / pop / reg-reg copy / spill / reload on one side, a constant held in a register (zero-piece)
  FRAME    frame layout: same instruction, other stack slot or frame size
  SCHED    scheduling: the same instruction at another place in its block (sched-order / store-order)
  LOCAL    local register pass: eax/ecx/edx renamed by one consistent mapping (rr-scratch); also every REG item
           of a row whose regwhatif verdict is NO-CHANGE / LOCAL (global pass already right: local-pass temporaries)
  LAYOUT   block layout: runs moved between blocks with the same control flow (cfgcmp verdict '-', 'O' or 'B')
ROOT = the earliest stage with >= 2 bytes that a cached what-if verdict does not mark as FOLLOWS; every later stage
FOLLOWS it. Cached verdicts (no recompiles; produced on 2026-12-01 builds, so a row changed since may be stale):
  _ilout/scc1/census_table.md  schedwhy --mixed per row   FOLLOWS(REGISTER/X87/KNOCK-ON) -> sched bytes follow;
                                                          BARRIER -> IL (statement order across a call / branch)
  _ilout/frc1/census_table.md  slotorder --solve per row  SOLVED-BY-TOOL edit = reference-count edit; FOLLOWS-* follow
  _ilout/rrc1/census_table.md  rr-scratch census          FOLLOWS* -> scratch follows; SHIFT-1 = knot shift edit
  _ilout/mcn1/*.txt            regwhatif --batch rows     verdict + MINCAUSE class of the register stage
  notes/il_targets.md          ilsolve rows               base -> edited IL score + edit kinds
--live: for a REG root without a cached regwhatif row run `regwhatif.py --batch` on it (one compile, ~10-60 s).
Location = first instruction of the root stage in original address order, with our address and source line (PDB).
"""
import argparse, json, os, re, subprocess, sys, tempfile
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import shapeclass as SC
import regtriage as rt
import cfgcmp
import lr2paths

SHARED = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')))
ILOUT = os.path.join(os.path.dirname(os.path.abspath(SHARED)), 'lr2-wt', '_ilout')
STAGES = ['IL', 'REG', 'FRAME', 'SCHED', 'LOCAL', 'LAYOUT']
MIN_BYTES = 2.0
SLOT = re.compile(r'\[(esp|ebp|SP)( [+-] (0x)?[0-9a-f]+)?\]')
REGJMP = re.compile(r'^j\w+ ')
STACKREG = re.compile(r'^mov (\w+, dword ptr \[(esp|ebp)[^\]]*\]|dword ptr \[(esp|ebp)[^\]]*\], \w+)$')

IL_EDIT = {
    'call-site': 'call / argument order or count (CO-1..CO-5, FE-O1, C3)',
    'inline-call': 'inline vs call (I1-I10, inlprobe / inlsites)',
    'expr-width': 'operand width / signedness (A1 types, PS2 signature)',
    'const-ref': 'constant / offset / global (CRF-1 pooled literal, D-rules)',
    'x87': 'x87 operand order / grouping (FP-A1/A2, X4 fporder, XR1)',
    'loop-form': 'loop form (A7, LS1-LS14)',
    'other': 'expression / statement shape (ilsolve, FE-O rules)',
    'block-layout': 'control flow (BL-1..4, A8 joins, K19 exits)',
    'zero-piece': 'constant in a register vs immediate (fx11 ZERO-PIECE)',
    'store-order': 'statement order across a call / branch (S1-S4, C1, Q7)',
    'sched-order': 'statement order across a call / branch (S1-S4, C1, Q7)',
}


# ------------------------------------------------------------------------------------------------ caches
def _rows(path, pat):
    out = []
    if os.path.exists(path):
        for l in open(path, encoding='utf-8', errors='replace'):
            m = re.match(pat, l)
            if m:
                out.append((m, l))
    return out


def load_caches():
    c = defaultdict(dict)
    for m, l in _rows(os.path.join(ILOUT, 'scc1', 'census_table.md'), r'^\| (0x[0-9a-f]+) \|'):
        cells = [x.strip() for x in l.strip().strip('|').split('|')]
        c[int(m.group(1), 16)]['scc1'] = cells[5] if len(cells) > 5 else ''
    for m, l in _rows(os.path.join(ILOUT, 'frc1', 'census_table.md'), r'^\| ([A-Z][A-Z0-9*/ -]*?) \| (0x[0-9a-f]+) \|'):
        cells = [x.strip() for x in l.strip().strip('|').split('|')]
        c[int(m.group(2), 16)]['frc1'] = (cells[0], cells[7] if len(cells) > 7 else '')
    for m, l in _rows(os.path.join(ILOUT, 'rrc1', 'census_table.md'), r'^\| (0x[0-9a-f]+) \|'):
        cells = [x.strip() for x in l.strip().strip('|').split('|')]
        if len(cells) > 5:
            c[int(m.group(1), 16)]['rrc1'] = (cells[5], cells[6] if len(cells) > 6 else '', cells[8] if len(cells) > 8 else '')
    for tag in ('mcn1', 'root1'):     # regwhatif --batch rows (root1/rw_*.txt: this tool's sweep, newest wins)
        d = os.path.join(ILOUT, tag)
        if os.path.isdir(d):
            for n in sorted(os.listdir(d)):
                if n.endswith('.txt'):
                    for m, l in _rows(os.path.join(d, n), r'^\| (0x[0-9a-f]+) \| [^|]+ \| ([A-Z-]+) \|'):
                        mc = re.search(r'MINCAUSE ([^|]*)\| classes ([^|]*)\|', l)
                        ed = l.split('|')[5].strip() if l.count('|') > 5 else ''
                        c[int(m.group(1), 16)]['reg'] = (m.group(2), mc.group(1).strip() if mc else ed[:100],
                                                         '%s/%s' % (tag, n))
    for m, l in _rows(os.path.join(SHARED, 'notes', 'il_targets.md'), r'^\| (0x[0-9a-f]+) \|'):
        cells = [x.strip() for x in l.strip().strip('|').split('|')]
        nums = re.findall(r'(\d+\.\d+|\d+)', cells[2]) if len(cells) > 2 else []
        if len(nums) >= 2 and not re.search(r'NOT A TARGET|REFUTED|no gain|invalid|NOT meaning', l, re.I):
            b, e = float(nums[0]), float(nums[1])
            if not (0 < b <= 100 and 0 < e <= 100):
                continue
            txt = cells[3] if len(cells) > 3 else ''
            # forced-decision rows on the board are levers of a LATER stage, not IL edits
            kind = 'LOCAL' if re.search(r'cursor|knot|rr def|FEWER step|SHIFT', txt) else (
                'REG' if re.search(r'regwhatif|pref|forced pick', txt, re.I) else 'IL')
            c[int(m.group(1), 16)].setdefault('ilrows', []).append((b, e, txt[:90], kind))
    return c


def live_reg(addr):
    """regwhatif --batch on one address -> (verdict, mincause, 'live') or None"""
    fd, p = tempfile.mkstemp(suffix='.txt', dir=os.path.join(ROOT, 'build'))
    os.write(fd, ('0x%x\n' % addr).encode())
    os.close(fd)
    try:
        out = subprocess.run([sys.executable, os.path.join(HERE, 'regwhatif.py'), '--batch', p], capture_output=True,
                             text=True, timeout=180, cwd=ROOT).stdout
    except subprocess.TimeoutExpired:
        return ('TIMEOUT', '', 'live')
    finally:
        os.unlink(p)
    for l in out.splitlines():
        m = re.match(r'^\| 0x[0-9a-f]+ \| [^|]+ \| ([A-Z-]+) \| ([^|]*)\| ([^|]*)\|', l)
        if m:
            mc = re.search(r'MINCAUSE ([^|]*)\|', l)
            return (m.group(1), (mc.group(1).strip() if mc else m.group(3).strip())[:120], 'live')
    return ('FAILED', out.strip().splitlines()[-1][:100] if out.strip() else '', 'live')


# ------------------------------------------------------------------------------------------------ stages
def nreg(t):
    return re.sub(r'st\(\d\)', 'ST', rt.RRE.sub('R', t))


def regmem(t):
    t = nreg(SLOT.sub('R', t)).replace('dword ptr R', 'R').replace('word ptr R', 'R').replace('byte ptr R', 'R')
    t = re.sub(r'^lea R, \[R \+ (\w+)\]$', r'add R, \1', t)
    t = re.sub(r'^lea R, \[R - (\w+)\]$', r'sub R, \1', t)
    t = re.sub(r'^lea R, \[R \+ R\]$', 'add R, R', t)
    return {'dec R': 'sub R, 1', 'inc R': 'add R, 1'}.get(t, t)


DATA = re.compile(r'\S+ \(DATA\)|\b0x[0-9a-f]{6}\b|\?\$S[^\s,\]]+')


def nslot(t):
    return SLOT.sub('[S]', t)


def stage_of(cls, a, b, cfgv, fsz=None):
    """compile stage of one residue item (a = orig text or None, b = ours or None)"""
    ctl = any(ch in cfgv for ch in 'LRDPC')
    if a is not None and b is not None and fsz and (a.replace('add', 'sub', 1), b.replace('add', 'sub', 1)) == fsz:
        return 'FRAME'   # epilogue add esp of a frame-size difference
    if a is not None and b is not None and re.match(r'^sub esp, \w+$', a) and re.match(r'^sub esp, \w+$', b):
        return 'FRAME'   # frame size
    if (a or '').startswith('start') or (b or '').startswith('start'):
        return 'JT'      # jump-table entry shifted by size differences before its target (crf1 FOLLOWS-JT)
    if a is not None and b is not None:
        if cls == 'esp-shift':
            return 'SCHED'   # unk1: same slot once rebased by push depth = knock-on of a push / call placed elsewhere
        if cls == 'x87-commute':
            return 'IL'      # unk1: commutative x87 operand order (X16 compare), not a slot difference
        if a != b and DATA.sub('D', a) == DATA.sub('D', b):
            return 'DATA'    # only a data / .bss / string address differs (crf1 FOLLOWS-DATA: static pairing)
        if a == b:
            if cls == 'block-layout':
                return 'IL' if ctl else 'LAYOUT'
            return 'SCHED'
        if nreg(a) == nreg(b):
            if cls == 'rr-scratch':
                return 'LOCAL'
            if cls in ('sched-order', 'store-order') and (set(rt.RRE.findall(a)) ^ set(rt.RRE.findall(b))) <= {'eax', 'ecx', 'edx', 'al', 'cl', 'dl'}:
                return 'SCHED'
            return 'REG'
        if nslot(a) == nslot(b):
            return 'FRAME'
        if nreg(nslot(a)) == nreg(nslot(b)):
            ra, rb = set(rt.RRE.findall(nslot(a))), set(rt.RRE.findall(nslot(b)))
            return 'FRAME' if (ra ^ rb) <= {'eax', 'ecx', 'edx', 'al', 'cl', 'dl'} else 'REG'   # scratch-only renames are later than the frame
        if REGJMP.match(a) and REGJMP.match(b):
            return 'IL' if ctl else 'LAYOUT'
        if cls == 'zero-piece':
            return 'REG'
        return 'IL'
    t = a if a is not None else b
    m = t.split(' ', 1)[0]
    if re.match(r'^(push|pop) e\w\w$', t) or re.match(r'^(mov|xchg) e\w\w, e\w\w$', t) or cls == 'zero-piece':
        return 'REG'
    if STACKREG.match(t):
        return 'REG'     # a spill / reload on one side only
    if m.startswith('j'):
        return 'IL' if ctl else 'LAYOUT'
    if cls in ('rr-scratch', 'reg-alloc'):
        return 'REG'
    return 'IL'


_LINES = [None]


def lines():
    if _LINES[0] is None:
        try:
            import triage
            _LINES[0] = triage.Lines(os.path.join(ROOT, 'build', 'LEGORacers2.pdb'), os.path.join(ROOT, 'build', 'tmp'))
        except Exception:
            _LINES[0] = False
    return _LINES[0]


def our_start(addr):
    """our exe address of the function (reccmp.json)"""
    if not hasattr(our_start, 'm'):
        our_start.m = {}
        try:
            for e in json.load(open(os.path.join(ROOT, 'build', 'reccmp.json')))['data']:
                if e.get('address') and e.get('recomp'):
                    our_start.m[int(str(e['address']), 16)] = int(str(e['recomp']), 16)
        except Exception:
            pass
    return our_start.m.get(addr)


def analyse(sc, addr, unit, objs, caches, live=False):
    from permuter import coff
    bo = sc.sc.base_obj(unit)
    if unit not in objs:
        objs[unit] = coff.Obj(bo) if os.path.exists(bo) else None
    r = sc.sc.score(addr, unit, bo, objs[unit]) if objs[unit] is not None else None
    if r is None or r.get('result') is None:
        return {'addr': addr, 'unit': unit, 'root': 'NOSCORE'}
    d = r['result'].diff
    score = round(100 * r['ratio'], 2)
    if r['ratio'] >= 1.0:
        return {'addr': addr, 'unit': unit, 'score': score, 'root': 'MATCHED'}
    w, sites, det = SC.classify(d.orig_inst, d.recomp_inst)
    o, n = SC.Side(d.orig_inst), SC.Side(d.recomp_inst)
    cfg = cfgcmp.analyse(o, n)
    cfgv = cfg['verdict']
    ca = caches.get(addr, {})
    items = []
    so = next((t for t in o.raw[:6] if t.startswith('sub esp, ')), None)
    sr = next((t for t in n.raw[:6] if t.startswith('sub esp, ')), None)
    fsz = (so, sr) if so and sr and so != sr else None
    for cls, i, j in det:
        a = o.raw[i] if i is not None else None
        b = n.raw[j] if j is not None else None
        st = stage_of(cls, a, b, cfgv, fsz)
        wt = o.size[i] if i is not None and j is not None else 0.5 * (o.size[i] if i is not None else n.size[j])
        oa = o.addr[i] if i is not None else None
        if oa is None and j is not None:   # one-sided ours: position of the nearest earlier orig-aligned instruction
            oa = None
        items.append(dict(cls=cls, st=st, w=wt, oa=oa, i=i, j=j, a=a, b=b))
    # one-sided IL items that pair up once registers and stack slots are one class and lea / add / inc / dec forms are
    # one form: a value in a register on one side and in a slot on the other, or lea against mov + add (allocation)
    pool = defaultdict(list)
    for it in items:
        if it['st'] == 'IL' and (it['a'] is None) != (it['b'] is None):
            pool[(it['a'] is None, regmem(it['a'] or it['b']))].append(it)
    for (ours_side, k), lst in list(pool.items()):
        if ours_side:
            continue
        other = pool.get((True, k), [])
        for x, y in zip(lst, other):
            x['st'] = y['st'] = 'REG'
            x['regmem'] = y['regmem'] = True
    # cached refinements
    notes = []
    scc = ca.get('scc1', '')
    if scc:
        kinds = set(re.findall(r'([A-Z][A-Z0-9-]+)\(', scc))
        if kinds and kinds <= {'FOLLOWS'}:
            for it in items:
                if it['st'] == 'SCHED':
                    it['st'], it['follows'] = 'SCHED', True
        if 'BARRIER' in kinds or 'CROSS-BARRIER' in scc:
            notes.append('schedwhy: CROSS-BARRIER (IL order)')
            if not ({'WINDOW', 'TIE', 'PRIORITY'} & kinds):
                for it in items:
                    if it['st'] == 'SCHED' and it['a'] == it['b'] and it['cls'] in ('sched-order', 'store-order'):
                        it['st'] = 'IL'
                        it['barrier'] = True
    rg = ca.get('reg')
    if rg and rg[0] in ('NO-CHANGE', 'LOCAL'):
        notes.append('regwhatif %s: every global range already has the original\'s register (%s)' % (rg[0], rg[2]))
        for it in items:
            if it['st'] == 'REG':
                it['st'], it['local'] = 'LOCAL', True
    rr = ca.get('rrc1')
    if rr and rr[0].startswith('FOLLOWS'):
        for it in items:
            if it['st'] == 'LOCAL' and not it.get('local'):
                it['follows'] = True
    fr = ca.get('frc1')
    if fr and fr[0].split(' ')[0] in ('FOLLOWS', 'NOT-FRAME', 'ALIGN-NOISE'):
        for it in items:
            if it['st'] == 'FRAME':
                it['follows'] = True
    byst = Counter()
    for it in items:
        byst[it['st']] += it['w']
    rootable = Counter()
    for it in items:
        if not it.get('follows'):
            rootable[it['st']] += it['w']
    # an IL row counts only when its edited IL beats the CURRENT build (older rows were overtaken by source edits)
    live_rows = [x for x in ca.get('ilrows', []) if x[1] > score + 0.05 and x[1] > x[0] and abs(x[0] - score) <= 1.5]
    il = max([x for x in live_rows if x[3] == 'IL'], key=lambda x: x[1] - score, default=None)
    for x in live_rows:
        if x[3] != 'IL':
            notes.append('il_targets %s lever %.2f->%.2f: %s' % (x[3], x[0], x[1], x[2][:80]))
    root = None
    for s in STAGES:
        if rootable[s] >= MIN_BYTES or (s == 'IL' and il):
            root = s
            break
    if root is None:
        root = max(STAGES, key=lambda s: byst[s]) if any(byst[s] for s in STAGES) else 'NONE'
        notes.append('every stage FOLLOWS per the caches; largest taken')
    first = sorted([it for it in items if it['st'] == root and it['oa'] is not None], key=lambda it: it['oa'])
    loc = first[0] if first else next((it for it in items if it['st'] == root), None)
    if loc is None:      # IL root from an ilsolve row only: the first residue instruction of any stage
        loc = min((it for it in items if it['oa'] is not None), key=lambda it: it['oa'], default=None)
    # location: our address + source line
    src = ''
    ours = None
    if loc is not None:
        j = loc['j']
        if j is None and loc['i'] is not None:     # orig-only: nearest our instruction aligned before it
            j = max([it['j'] for it in items if it['j'] is not None and it['oa'] is not None and it['oa'] <= loc['oa']] or [0])
        st0 = our_start(addr)
        if st0 is not None and j is not None and n.addr[j] is not None and n.addr[0] is not None:
            ours = st0 + (n.addr[j] - n.addr[0])
            L = lines()
            if L:
                try:
                    got = L.lookup(ours)
                    if got:
                        src = '%s:%s' % got
                except Exception:
                    pass
    # suggested edit kind
    edit, ev = '', ''
    if root == 'IL':
        if il:
            edit, ev = 'IL edit: %s' % il[2], 'il_targets %.2f->%.2f' % (il[0], il[1])
        elif loc and loc.get('barrier'):
            edit, ev = IL_EDIT['sched-order'], 'schedwhy CROSS-BARRIER (scc1)'
        else:
            ilw = Counter()
            for it in items:
                if it['st'] == 'IL':
                    ilw[it['cls']] += it['w']
            top = loc['cls'] if loc else (max(ilw, key=ilw.get) if ilw else 'other')
            edit, ev = IL_EDIT.get(top, IL_EDIT['other']), 'listing (%s; cfg %s)' % (top, cfgv)
    elif root == 'REG':
        rg = ca.get('reg')
        if rg is None and live:
            rg = live_reg(addr)
        if rg:
            edit, ev = 'regwhatif %s%s' % (rg[0], (' MINCAUSE ' + rg[1]) if rg[1] else ''), rg[2]
        else:
            edit, ev = 'register priority / preference (tiekey, regwhatif)', 'listing'
    elif root == 'FRAME':
        edit, ev = ('slotorder: %s' % fr[1][:90], 'frc1 %s' % fr[0]) if fr else ('slot order (slotorder --orig)', 'listing')
    elif root == 'SCHED':
        edit, ev = ('schedwhy: %s' % scc[:90], 'scc1') if scc else ('scheduling (schedwhy --mixed)', 'listing')
    elif root == 'LOCAL':
        lv = [x for x in live_rows if x[3] == 'LOCAL']
        if lv:
            edit, ev = 'forced local decision: %s' % lv[0][2][:90], 'il_targets %.2f->%.2f' % (lv[0][0], lv[0][1])
        elif rr and not rr[0].startswith('FOLLOWS'):
            edit, ev = 'rr: %s %s' % (rr[0], rr[1][:60]), 'rrc1'
        elif rg and rg[0] in ('NO-CHANGE', 'LOCAL'):
            edit, ev = 'local pass temporaries (localwhatif events, unnamegen + decdist LP4, knot shift)', 'regwhatif ' + rg[0]
        else:
            edit, ev = 'scratch rotation (localwhatif, knot shift)', 'listing'
    elif root == 'LAYOUT':
        edit, ev = 'block order (cfg %s)' % cfgv, 'cfgcmp'
    total = sum(byst.values())
    # confidence: HIGH = a what-if tool names the root (ilsolve row, cached / live verdict) or the root stage holds
    # >= 25% of the residue; LOW = a small root ahead of a big later stage (it may be independent of it)
    later = {s: byst[s] for s in STAGES[STAGES.index(root) + 1:] if byst[s] and not all(
        it.get('follows') for it in items if it['st'] == s)} if root in STAGES else {}
    big = max(later, key=later.get) if later else ''
    tool = not ev.startswith('listing') and not ev.startswith('schedwhy CROSS-BARRIER')
    conf = 'HIGH' if (tool and (il or byst[root] >= 4)) or byst[root] >= 0.25 * total or (
        ev.startswith('schedwhy CROSS-BARRIER') and byst[root] >= max(4, 0.1 * total)) else 'LOW'
    return {'addr': addr, 'unit': unit, 'score': score, 'root': root, 'cfg': cfgv, 'rt': rt.triage(r['result'])['cls'],
            'conf': conf, 'next': ('%s %.0f' % (big, later[big])) if big else '',
            'bytes': {s: round(byst[s], 1) for s in STAGES + ['JT', 'DATA'] if byst[s]}, 'total': round(total, 1),
            'root_bytes': round(byst[root], 1), 'orig_at': ('0x%x' % loc['oa']) if loc and loc['oa'] else '-',
            'ours_at': ('0x%x' % ours) if ours else '-', 'src': src, 'first': (loc['a'] or '') + ' | ' + (loc['b'] or '') if loc else '',
            'first_cls': loc['cls'] if loc else '', 'edit': edit, 'evidence': ev, 'notes': notes,
            'il': il, 'items': items}


def selftest():
    cases = [('frame', 'mov dword ptr [ebp + 8], ecx', 'mov dword ptr [ebp - 0x4c], ecx', 'FRAME'),
             ('sched-order', 'mov dword ptr [ebp + 8], eax', 'mov dword ptr [ebp - 0x10], edx', 'FRAME'),
             ('sched-order', 'mov al, byte ptr [ebp + 0xd]', 'mov al, byte ptr [edx + 0xd]', 'REG'),
             ('sched-order', 'mov ecx, dword ptr [esi + 0x6c]', 'mov ecx, dword ptr [esi + 0x6c]', 'SCHED'),
             ('rr-scratch', 'mov eax, dword ptr [esi]', 'mov ecx, dword ptr [esi]', 'LOCAL'),
             ('reg-alloc', 'mov ebp, ecx', 'mov esi, eax', 'REG'),
             ('const-ref', 'cmp edi, ?$S29@?8??Init@cW@@ (DATA)', 'cmp edi, NoName (DATA)', 'DATA'),
             ('const-ref', 'mov ecx, dword ptr [esi + 0x160]', 'mov ecx, dword ptr [esi + 0x15c]', 'IL'),
             ('x87', 'fmul st(2)', 'fmul st(1)', 'REG'),
             ('other', 'start + 0x43', 'start + 0x53', 'JT'),
             ('frame', 'sub esp, 0x20', 'sub esp, 0x1c', 'FRAME'),
             ('other', 'push ebx', None, 'REG'),
             ('x87', 'fld dword ptr [edx]', None, 'IL')]
    bad = 0
    for cls, a, b, want in cases:
        got = stage_of(cls, a, b, '-')
        bad += got != want
        print('%-4s %-12s %-40s | %-40s -> %s (want %s)' % ('ok' if got == want else 'FAIL', cls, a, b, got, want))
    for x, y in (('lea ecx, [eax + 0x14]', 'add ecx, 0x14'), ('dec edx', 'lea edx, [edi - 1]'),
                 ('cmp ebp, eax', 'cmp dword ptr [esp + 0x1c], eax')):
        ok = regmem(x) == regmem(y)
        bad += not ok
        print('%-4s regmem %s == %s' % ('ok' if ok else 'FAIL', x, y))
    return 1 if bad else 0


def units_map():
    import fscore
    units = {}
    srcdir = os.path.join(ROOT, 'src')
    for nm in lr2paths.src_names(srcdir=srcdir):
        if nm.endswith(('.cpp', '.c')):
            for m in fscore.ANN.findall(open(lr2paths.srcfile(nm, srcdir), errors='replace').read()):
                units.setdefault(int(m, 16), nm)
    return units


def fmt(res, v=False):
    if res['root'] in ('NOSCORE', 'MATCHED', 'NOUNIT'):
        return '0x%x %s %s' % (res['addr'], res.get('unit'), res['root'])
    s = ['0x%x %s score=%s rt=%s cfg=%s  ROOT %s [%s] (%.1f of %.1f B) at orig %s ours %s %s' % (
        res['addr'], res['unit'], res['score'], res['rt'], res['cfg'], res['root'], res['conf'], res['root_bytes'], res['total'],
        res['orig_at'], res['ours_at'], res['src'])]
    s.append('   first: [%s] %s' % (res['first_cls'], res['first'][:110]))
    s.append('   edit:  %s   (%s)' % (res['edit'], res['evidence']))
    fol = ['%s %.0f' % (k, b) for k, b in res['bytes'].items() if k != res['root']]
    if fol:
        s.append('   FOLLOWS it: ' + ', '.join(fol))
    for nn in res['notes']:
        s.append('   note: ' + nn)
    if v:
        for it in sorted(res['items'], key=lambda it: (it['oa'] or 1 << 30)):
            s.append('     %-7s %-12s %-8s %-40s | %s%s' % (it['st'], it['cls'], '0x%x' % it['oa'] if it['oa'] else '',
                                                    (it['a'] or '')[:40], (it['b'] or '')[:50], ' FOLLOWS' if it.get('follows') else ''))
    return '\n'.join(s)


KNOWN = ('IL edit', 'slotorder: ', 'rr: SHIFT-1', 'MINCAUSE PREF', 'MINCAUSE AVAIL', 'MINCAUSE CONST', 'MINCAUSE BENEFIT',
         'MINCAUSE MEM', 'schedwhy: WINDOW')


def report(rows, path, census):
    L = ['# Root-cause map of the open functions (root1, tools/rootcause.py)', '',
         'Generated by `python tools/rootcause.py --census --out notes/progress/rootcause.md` on one build of integration.',
         'ROOT = the earliest compile stage (IL -> REG -> FRAME -> SCHED -> LOCAL -> LAYOUT) with >= 2 residue bytes that',
         'a cached what-if verdict (scc1 schedwhy, frc1 slotorder, rrc1 rr census, mcn1 regwhatif, il_targets ilsolve) does',
         'not mark as FOLLOWS. Every later stage FOLLOWS the root: fix the root first, then rebuild and re-run the tool.',
         'Location = first root-stage instruction (original address, ours, our source line). Edit = suggested edit kind',
         '(evidence in brackets: `listing` = from the instruction classes only, a hint).', '']
    ok = [r for r in rows if r['root'] in STAGES]
    agg = defaultdict(lambda: [0, 0.0, 0.0, 0, 0.0])
    for r in ok:
        agg[r['root']][0] += 1
        agg[r['root']][1] += r['total']
        agg[r['root']][2] += r['root_bytes']
        if r['conf'] == 'HIGH':
            agg[r['root']][3] += 1
            agg[r['root']][4] += r['total']
    tot = sum(v[1] for v in agg.values()) or 1
    L += ['## Summary: root class -> functions / bytes', '',
          'HIGH = a what-if tool names the root (ilsolve row beating the current build, cached schedwhy / slotorder / rr /',
          'regwhatif verdict) or the root stage holds >= 25% of the residue; LOW = a small root stage ahead of a larger later',
          'one (column `largest later` in the rows): try the root first, but the later stage may be independent.', '',
          '| root class | functions | HIGH | residue bytes of those rows | of HIGH rows | share | root-stage bytes | later stages (FOLLOWS) bytes |',
          '|---|---|---|---|---|---|---|---|']
    for s in STAGES:
        if s in agg:
            v = agg[s]
            L.append('| %s | %d | %d | %.0f | %.0f | %.1f%% | %.0f | %.0f |' % (s, v[0], v[3], v[1], v[4], 100 * v[1] / tot,
                                                                         v[2], v[1] - v[2]))
    other = [r for r in rows if r['root'] not in STAGES]
    if other:
        L.append('| (not scored: %s) | %d | | | | |' % (', '.join(sorted({r['root'] for r in other})), len(other)))
    # stage-bytes vs root: how many bytes of each stage are symptoms
    sym = defaultdict(lambda: [0.0, 0.0])
    for r in ok:
        for s, b in r['bytes'].items():
            sym[s][0 if s == r['root'] else 1] += b
    L += ['', '## Each stage: bytes that are a ROOT vs bytes that FOLLOW an earlier stage', '',
          '| stage | root bytes | follows bytes | follows share |', '|---|---|---|---|']
    for s in STAGES:
        if s in sym:
            a, b = sym[s]
            L.append('| %s | %.0f | %.0f | %.0f%% |' % (s, a, b, 100 * b / ((a + b) or 1)))
    # IL roots by the class of their first instruction (what kind of front-end edit to look for)
    ilk = defaultdict(lambda: [0, 0.0, 0])
    for r in ok:
        if r['root'] == 'IL':
            k = 'il_targets edit' if r['evidence'].startswith('il_targets') else (
                'CROSS-BARRIER statement order' if 'CROSS-BARRIER' in r['evidence'] else r['first_cls'] or '?')
            ilk[k][0] += 1
            ilk[k][1] += r['total']
            ilk[k][2] += r['conf'] == 'HIGH'
    L += ['', '## IL roots by kind (first root instruction class, or the evidence that named it)', '',
          '| kind | functions | HIGH | residue bytes of those rows | edit to look for |', '|---|---|---|---|---|']
    for k, v in sorted(ilk.items(), key=lambda kv: -kv[1][1]):
        L.append('| %s | %d | %d | %.0f | %s |' % (k, v[0], v[2], v[1], IL_EDIT.get(k, 'see the row')))
    # good matcher / Qwen packets
    good = [r for r in ok if any(k in r['edit'] for k in KNOWN) and r['evidence'] != 'listing']
    good.sort(key=lambda r: -r['total'])
    L += ['', '## 20 rows whose root is one concrete edit kind with a known rule (matcher / Qwen packets)', '',
          '| fn | unit | score | B | root | location | edit | evidence |', '|---|---|---|---|---|---|---|---|']
    for r in good[:20]:
        L.append('| 0x%x | %s | %s | %.0f | %s | %s | %s | %s |' % (r['addr'], r['unit'], r['score'], r['total'], r['root'],
                                                             r['src'] or r['ours_at'], r['edit'][:110].replace('|', '/'), r['evidence']))
    L += ['', '## Rows (sorted by residue bytes)', '',
          '| fn | unit | score | B | root | root B | orig / ours / source line | first root instruction (orig / ours) | edit kind | evidence | largest later | FOLLOWS |',
          '|---|---|---|---|---|---|---|---|---|---|---|---|']
    for r in sorted(rows, key=lambda r: -r.get('total', 0)):
        if r['root'] not in STAGES:
            L.append('| 0x%x | %s | %s | | %s | | | | | | | |' % (r['addr'], r.get('unit'), r.get('score', ''), r['root']))
            continue
        fol = ', '.join('%s %.0f' % (k, b) for k, b in r['bytes'].items() if k != r['root'])
        L.append('| 0x%x | %s | %s | %.0f | %s %s | %.0f | %s / %s / %s | `%s` | %s | %s | %s | %s |' % (
            r['addr'], r['unit'], r['score'], r['total'], r['root'], r['conf'], r['root_bytes'], r['orig_at'], r['ours_at'],
            r['src'] or '-', r['first'][:80].replace('|', '/').replace('`', "'"), r['edit'][:100].replace('|', '/'),
            r['evidence'], r['next'] or '-', fol or '-'))
    open(path, 'w', encoding='utf-8').write('\n'.join(L) + '\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--census', action='store_true', help='every row of notes/progress/census.json (shared checkout)')
    ap.add_argument('--out', help='write the markdown map here')
    ap.add_argument('--tsv', help='also write one tab-separated row per function')
    ap.add_argument('--live', action='store_true', help='run regwhatif on REG roots without a cached row')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--json', help='also write one JSON line per function (with every residue item) to this file')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    jout = open(a.json, 'w') if a.json else None
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for l in open(a.list):
            m = re.search(r'0x[0-9a-fA-F]+', l)
            if m:
                addrs.append(int(m.group(0), 16))
    census = None
    if a.census:
        if not os.path.exists(os.path.join(SHARED, 'notes', 'progress', 'census.json')): raise SystemExit('rootcause.py: needs ' + os.path.join(SHARED, 'notes', 'progress', 'census.json') + ' (local notes data, not in the repo)')
        census = json.load(open(os.path.join(SHARED, 'notes', 'progress', 'census.json')))
        addrs += [int(r['addr'], 16) for r in census['rows']]
    import c2replay as C
    sc = C.Score()
    caches = load_caches()
    units = units_map()
    objs = {}
    rows = []
    tsv = open(a.tsv, 'w') if a.tsv else None
    for ad in addrs:
        u = units.get(ad)
        if not u:
            res = {'addr': ad, 'unit': None, 'root': 'NOUNIT'}
        else:
            try:
                res = analyse(sc, ad, u, objs, caches, live=a.live)
            except Exception as e:
                res = {'addr': ad, 'unit': u, 'root': 'ERROR', 'err': str(e)[:100]}
        rows.append(res)
        print(fmt(res, a.v), flush=True)
        if jout:
            jout.write(json.dumps({k: v for k, v in res.items()}, default=str) + '\n')
        if tsv and res['root'] in STAGES:
            tsv.write('0x%x\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (ad, u, res['score'], res['total'], res['root'], res['src'],
                                                         res['edit'], json.dumps(res['bytes'])))
    if a.out:
        report(rows, a.out, census)
    return 0


if __name__ == '__main__':
    sys.exit(main())
