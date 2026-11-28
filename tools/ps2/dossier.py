"""PS2 dossier for one PC function: what the PS2 build says about it (worker pt1).

  python tools/ps2/dossier.py 0xADDR [0xADDR ...] [--build DIR] [--db DIR] [--no-layout] [--all-stores]
  python tools/ps2/dossier.py --validate        # the retro-test cases of notes/process_review_2026-11-21.md s.5

A LOOKUP, not a required step. Prints, for the PC original function at ADDR and its PS2 pair (ps1's matcher,
build/ps1/matches.json; see notes/ps2_names.md for the bands):
  * PS2 name / signature, original file, binding, pair band + evidence; PC `ret N` against the PS2 parameter count
  * frame sizes: PS2 `addiu sp,sp,-N` (and the DWARF frame where one exists), PC pushes + `sub esp,N`
  * PS2 callees in call order, each flagged: called on PC too / PC copy exists but this PC function does not call
    it (= INLINED on PC) / multidef inline helper with no PC copy (= inlined on PC) / file-static (probably
    inlined) / unpaired. Then PC callees with no PS2 counterpart call.
  * store order: member stores (offset, base register) and CALL markers for PS2 (delay-slot stores before their
    call), the PC original and our build (when build/reccmp.json pairs it), with a similarity ratio
  * the class's inline helpers (PS2 multidef functions of the class) with their PC out-of-line copy if any
  * the DWARF layout of the class when the PS2 .debug section has it (tools/ps2/dwarf1.py)

Caveats: LOW pairs are hints only. Never take a PS2 parameter list over the PC `ret N` (platform signatures
differ). MW inlines too, so "called on PS2" is not proof of an out-of-line helper on PC; the flag means only that
the PC original has no call there.
Databases: build/ps1/{ps2db,pcdb,matches}.json; when missing they are regenerated (about 10 s:
ps2db.py, pcdb.py, ps2match.py). Inputs are the user's disc files outside the repository; derived facts only.
"""
import argparse, collections, difflib, json, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import elf32

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import lr2paths
SHARED = os.environ.get("LR2_SHARED") or lr2paths.SHARED
EXTRACT = lr2paths.EXTRACT
ELF = os.path.join(EXTRACT, "SLUS_200.42")
EXE = os.path.join(SHARED, "iso", "install", "LEGO Racers 2.exe")
MIPS_REGS = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
             's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']


def find_db(explicit):
    cands = [explicit] if explicit else [os.path.join(ROOT, 'build', 'ps1'), os.path.join(SHARED, 'build', 'ps1'),
                                         os.path.join(os.path.dirname(SHARED), 'lr2-wt', 'ps1', 'build', 'ps1')]
    for c in cands:
        if c and all(os.path.exists(os.path.join(c, n + '.json')) for n in ('ps2db', 'pcdb', 'matches')):
            return c
    out = os.path.join(ROOT, 'build', 'ps1')
    print('dossier: no PS2 databases found; regenerating into %s (ps2db, pcdb, ps2match; ~10 s)' % out, file=sys.stderr)
    os.makedirs(out, exist_ok=True)
    for s in ('ps2db.py', 'pcdb.py', 'ps2match.py'):
        subprocess.run([sys.executable, os.path.join(HERE, s)], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    return out


def pe_map(d):
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 52)[0]
    secs = []
    for i in range(n):
        o = pe + 24 + opt + i * 40
        vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8)
        secs.append((base + va, max(vs, rs), ro, rs))
    return secs


def pe_read(d, secs, a, n):
    for va, sz, ro, rs in secs:
        if va <= a < va + sz:
            o = ro + a - va
            return d[o:o + min(n, rs - (a - va))]
    return b''


class Db:
    def __init__(self, dbdir, build):
        self.dbdir = dbdir
        ps2 = json.load(open(os.path.join(dbdir, 'ps2db.json')))
        pc = json.load(open(os.path.join(dbdir, 'pcdb.json')))
        mt = json.load(open(os.path.join(dbdir, 'matches.json')))
        self.P = {f['addr']: f for f in ps2['funcs']}
        self.C = {f['addr']: f for f in pc['funcs']}
        self.pc2ps = {p['pc']: p for p in mt['pairs']}
        self.ps2pc = collections.defaultdict(list)
        for p in mt['pairs']:
            self.ps2pc[p['ps2']].append(p)
        self.multidef = collections.defaultdict(list)
        for f in ps2['funcs']:
            if f.get('bind') == 'multidef':
                self.multidef[cls_of(f['name'])].append(f)
        self.elf = elf32.Elf32(ELF)
        self.exe = open(EXE, 'rb').read()
        self.secs = pe_map(self.exe)
        self.build = build
        self.ours = None
        self._dwarf = None
        self._thunk = {}

    # ---------------------------------------------------------------- our build
    def our_func(self, a):
        """-> (our VA, size, score) through build/reccmp.json + the PDB's proc sizes, or None"""
        if self.ours is None:
            self.ours = {}
            rc = os.path.join(self.build, 'reccmp.json')
            exe = os.path.join(self.build, 'LEGORacers2.exe')
            if os.path.exists(rc) and os.path.exists(exe):
                for e in json.load(open(rc))['data']:
                    if e.get('recomp'):
                        self.ours[int(e['address'], 16)] = (int(e['recomp'], 16), e.get('matching'), e.get('name'))
                self.our_exe = open(exe, 'rb').read()
                self.our_secs = pe_map(self.our_exe)
                self.our_sizes = self._our_sizes()
        r = self.ours.get(a)
        if not r:
            return None
        return r[0], self.our_sizes.get(r[0]), r[1], r[2]

    def _our_sizes(self):
        sys.path.insert(0, os.path.join(ROOT, 'tools'))
        try:
            import typeaudit
            path = typeaudit.dump(self.build, 's')
        except Exception as ex:  # no cvdump / pdb: no sizes
            print('dossier: no proc sizes from the PDB (%s)' % ex, file=sys.stderr)
            return {}
        secs = [s[0] for s in self.our_secs]
        out = {}
        for ln in open(path, encoding='utf-8', errors='replace'):
            m = re.search(r'S_[GL]PROC32: \[([0-9A-F]{4}):([0-9A-F]{8})\], Cb: ([0-9A-F]+)', ln)
            if m:
                out[secs[int(m.group(1), 16) - 1] + int(m.group(2), 16)] = int(m.group(3), 16)
        return out

    def dwarf(self):
        if self._dwarf is None:
            import dwarf1
            self._dwarf = dwarf1.Dwarf(ELF, elf=self.elf)
        return self._dwarf


def cls_of(name):
    m = re.match(r'([\w<>,]+(?:::[\w<>,]+)*)::~?[\w]+\(', name) or re.match(r'(.+)::[^:(]+\(', name)
    return m.group(1) if m else ''


def ps2_params(name):
    m = re.search(r'\((.*)\)', name)
    if not m or m.group(1) in ('', 'void'):
        return []
    depth, cur, out = 0, '', []
    for ch in m.group(1):
        if ch in '<(':
            depth += 1
        elif ch in '>)':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip()); cur = ''
        else:
            cur += ch
    out.append(cur.strip())
    return out


# ---------------------------------------------------------------- disassembly

def x86_insns(code, a):
    import capstone as cs
    md = cs.Cs(cs.CS_ARCH_X86, cs.CS_MODE_32)
    md.skipdata = True
    return list(md.disasm(code, a))


ST_MN = {'mov', 'fstp', 'fst', 'fistp', 'fist', 'and', 'or', 'add', 'sub', 'inc', 'dec', 'xor', 'movsd', 'movsb',
         'movsw', 'stosd', 'stosb', 'stosw', 'neg', 'not', 'shl', 'shr', 'sar'}
MEM = re.compile(r'(?:byte|word|dword|qword|tbyte) ptr \[([^\]]+)\]')


def x86_stores(code, a, funcs=None):
    """member / global stores and calls, in order: ('st', base, off) | ('call', target)"""
    out = []
    pushes, sub = 0, None
    prologue = True
    frame_ebp = False  # ebp is a frame pointer only after `mov ebp, esp`; otherwise an ordinary base register
    for ins in x86_insns(code, a):
        m, op = ins.mnemonic, ins.op_str
        if prologue:
            if m == 'push' and not op.startswith('0x'):
                pushes += 1
                continue
            if m == 'sub' and op.startswith('esp, ') and sub is None:
                sub = int(op.split(', ')[1], 0)
                continue
            if m == 'mov' and op in ('ebp, esp',):
                frame_ebp = True
                continue
            prologue = False
        if m == 'call':
            out.append(('call', int(op, 0) if op.startswith('0x') else op))
            continue
        if m == 'jmp' and op.startswith('0x') and funcs is not None and int(op, 0) in funcs and not (a <= int(op, 0) < a + len(code)):
            out.append(('call', int(op, 0)))  # tail jump
            continue
        if m.startswith('rep'):
            out.append(('st', 'rep', m))
            continue
        if m not in ST_MN:
            continue
        dst = op.split(', ')[0]
        if m in ('inc', 'dec', 'neg', 'not') or ',' in op or m in ('fstp', 'fst', 'fistp', 'fist'):
            mo = MEM.match(dst)
            if not mo:
                continue
            e = mo.group(1).replace(' ', '')
            if 'esp' in e or ('ebp' in e and frame_ebp):
                continue
            mm = re.match(r'^(e[a-z]{2})(?:\+e[a-z]{2}(?:\*\d)?)?([+-]0x[0-9a-f]+|[+-]\d+)?$', e)
            if mm:
                out.append(('st', mm.group(1), int(mm.group(2), 0) if mm.group(2) else 0))
            elif re.match(r'^0x[0-9a-f]+$', e):
                out.append(('st', 'abs', int(e, 16)))
            else:
                out.append(('st', e, None))
    return out, pushes, sub


def mips_stores(db, f):
    """PS2 stores and calls; a store in a jal delay slot is emitted before the call"""
    import capstone as cs
    md = cs.Cs(cs.CS_ARCH_MIPS, cs.CS_MODE_MIPS64 | cs.CS_MODE_LITTLE_ENDIAN)
    md.skipdata = True
    code = db.elf.read(f['addr'], f['size']) or b''
    out = []
    frame = None
    pend = None
    callees = iter(f.get('callees', []))
    for ins in md.disasm(code, f['addr']):
        m, op = ins.mnemonic, ins.op_str
        item = None
        if m == 'addiu' and frame is None and op.startswith('$sp, $sp, -'):
            frame = int(op.split('-')[1], 0)
        if m in ('sw', 'sh', 'sb', 'sd', 'sq', 'swc1', 'sdc1', 'swl', 'swr', 'sdl', 'sdr'):
            mo = re.search(r'(-?0x[0-9a-f]+|-?\d+)?\(\$(\w+)\)$', op)
            if mo and mo.group(2) not in ('sp', 'fp'):
                item = ('st', 'gp' if mo.group(2) == 'gp' else mo.group(2), int(mo.group(1), 0) if mo.group(1) else 0)
        if pend is not None:
            if item:
                out.append(item)
            out.append(pend)
            pend = None
            continue
        if m in ('jal', 'jalr'):
            pend = ('call', int(op, 0) if m == 'jal' and op.startswith('0x') else 'indirect')
            continue
        if item:
            out.append(item)
    if pend:
        out.append(pend)
    return out, frame


def seq_str(seq, names=None):
    """stores as offsets; the base register is printed as `reg:` when it changes"""
    parts = []
    last = None
    for it in seq:
        if it[0] == 'st' and it[1] not in ('abs', 'gp', 'rep') and it[2] is not None and it[1] != last:
            last = it[1]
            parts.append('%s:%#x' % (it[1], it[2]))
            continue
        if it[0] == 'more':
            parts.append('... (+%d, --all-stores)' % it[1])
        elif it[0] == 'call':
            parts.append('CALL' + ('(%s)' % names(it[1]) if names and isinstance(it[1], int) else ''))
        elif it[2] is None or it[1] == 'rep':
            parts.append('%s' % it[2] if it[1] == 'rep' else '[%s]' % it[1])
        elif it[1] in ('abs', 'gp'):
            parts.append('%s:%#x' % (it[1], it[2]))
        else:
            parts.append('%#x' % it[2])
    return ' '.join(parts)


def key(seq):
    return ['C' if it[0] == 'call' else ('g' if it[1] in ('abs', 'gp') else it[2]) for it in seq]


# ---------------------------------------------------------------- the dossier

def dossier(db, a, out=print, layout=True, all_stores=False):
    pr = db.pc2ps.get(a)
    c = db.C.get(a, {})
    if not c:
        out('%#x: not a function start in ghidra_out2/functions.csv' % a)
        return None
    our = db.our_func(a)
    out('== %#x  %s  [%s]  PC size %d, ret %s' % (a, c.get('name') or c.get('gname'), c.get('unit') or '-', c['size'],
                                                c.get('retn')))
    if our:
        out('   ours: %#x size %s, %s%%' % (our[0], our[1], '%.1f' % (100 * our[2]) if our[2] is not None else '?'))
    if not pr:
        out('   no PS2 pair (see notes/ps2_names.md for coverage)')
        return dict(pair=None)
    f = db.P[pr['ps2']]
    out('   PS2: %s' % f['name'])
    out('        file "%s", %s, pair %s %s (stage %s)%s' % (f['file'], f.get('bind'), pr['band'], pr['ev'], pr['stage'],
                                                         '  -- LOW: hint only' if pr['band'] == 'LOW' else ''))
    params = ps2_params(f['name'])
    words = (c.get('retn') or 0) // 4
    note = ''
    if c.get('retn') == 0 and params:
        note = '  (ret 0: caller cleans up - __cdecl / static / varargs; no count check)'
    elif c.get('retn') and len(params) != words:
        dbl = sum(1 for p in params if p.strip() == 'double')
        if len(params) + dbl != words:
            note = '  <-- differs (PC ret %d = %d stack words; trust the PC ret, or the pair is wrong; __cdecl / '\
                   'varargs / by-value structs also break this)' % (c['retn'], words)
    out('        params %d: (%s); PC ret %s%s' % (len(params), ', '.join(params), c.get('retn'), note))
    # ---- frames and stores
    ps2seq, ps2frame = mips_stores(db, f)
    code = pe_read(db.exe, db.secs, a, c['size'])
    pcseq, pushes, sub = x86_stores(code, a, db.C)
    dwf = None
    try:
        dwf = next((g for g in db.dwarf().funcs if g['lo'] == f['addr']), None) if layout else None
    except Exception:
        dwf = None
    out('   frame: PS2 %s%s | PC %d pushes, sub esp %s' % (
        '%#x' % ps2frame if ps2frame else 'none (leaf)',
        ' (DWARF frame %s)' % ('%#x' % dwf['frame'] if isinstance(dwf.get('frame'), int) else dwf.get('frame')) if dwf else '',
        pushes, '%#x' % sub if sub is not None else '-'))
    if dwf:
        out('   DWARF params: %s' % ', '.join('%s %s' % (p['type'], p['name']) for p in dwf['params']))
        out('   DWARF locals: %s' % (', '.join('%s %s' % (v['type'], v['name']) for v in dwf['locals']) or '-'))
    # ---- callees
    pccal = collections.Counter(c.get('callees', []))
    for it in pcseq:  # tail jumps are not in pcdb's callees
        if it[0] == 'call' and isinstance(it[1], int) and it[1] not in pccal and it[1] in db.C and it[1] not in c.get('callees', []):
            pccal[it[1]] += 1
    left = collections.Counter(pccal)
    out('   PS2 callees in order (%d):' % len(f.get('callees', [])))
    inl = []
    helper_hits = collections.Counter()
    weak = {}
    ps2_paired = set(q['pc'] for t in f.get('callees', []) for q in db.ps2pc.get(t, []))
    pc_extra = [x for x in pccal if x not in ps2_paired]

    def via(qs):
        """a PC callee of ours that the PS2 function does not call, which itself calls the PC copy"""
        for h in pc_extra:
            hc = db.C.get(h, {}).get('callees', [])
            if any(q['pc'] in hc for q in qs):
                return h
        return None
    for i, t in enumerate(f.get('callees', [])):
        g = db.P.get(t)
        if not g:
            out('     %2d ? %#x' % (i + 1, t))
            continue
        qs = db.ps2pc.get(t, [])
        kind = g.get('bind') or '-'
        hit = next((q for q in qs if left.get(q['pc'], 0) > 0), None)
        if hit:
            st = 'called on PC too (%#x)' % hit['pc']
            left[hit['pc']] -= 1
        elif qs and via(qs):
            h = via(qs)
            st = 'called on PC through helper %#x %s (a PC call the PS2 does not have)' % (
                h, (db.C.get(h, {}).get('name') or '')[:40])
            helper_hits[h] += 1
        elif qs:
            st = 'INLINED on PC: PC copy %s exists, not called here' % ' '.join('%#x' % q['pc'] for q in qs[:3])
            inl.append(g['name'])
        elif kind == 'multidef':
            st = 'INLINED on PC: inline helper (multidef), no PC out-of-line copy'
            inl.append(g['name'])
        elif kind == 'local':
            st = 'file-static, no PC pair: probably inlined on PC'
            inl.append(g['name'])
        else:
            st = 'unpaired (library / PS2-only / not matched)'
        out('     %2d %-8s %-60s %s' % (i + 1, kind, g['name'][:60], st))
    rest = [(x, n) for x, n in left.items() if n > 0]
    out('   PC callees with no PS2 call: %s' % (', '.join('%#x %s%s' % (x, (db.C.get(x, {}).get('name') or '')[:40],
                                                                     ' x%d' % n if n > 1 else '') for x, n in rest[:12]) or 'none'))
    for h, n in list(helper_hits.items()):
        hc = db.C.get(h, {})
        k = len(hc.get('callees', []))
        strong = k and n * 2 >= k
        if not strong:
            weak[h] = helper_hits.pop(h)
        out('   %s: the PC original calls %#x %s (size %d, %d call sites); %d PS2 calls made directly here land in its callees%s' % (
            'HELPER BOUNDARY' if strong else 'weak helper link', h, hc.get('name') or '', hc.get('size', 0), k, n,
            ' (PS2 inlined a helper, or the PC split one out)' if strong else
            ' (under half of its calls: maybe a shared utility, not a split helper)'))
    # ---- store order
    def nm_ps2(t):
        g = db.P.get(t)
        return (g['name'].split('(')[0].split('::')[-1]) if g else '%#x' % t

    def nm_pc(t):
        q = db.C.get(t)
        return (q.get('name') or q.get('gname') or '').split('::')[-1] if q else '%#x' % t
    r_orig = difflib.SequenceMatcher(None, key(pcseq), key(ps2seq), autojunk=False).ratio()
    line = '   store order (member offsets, g = global, CALL): PS2~orig %.2f' % r_orig
    oseq = None
    if our and our[1]:
        ocode = pe_read(db.our_exe, db.our_secs, our[0], our[1])
        oseq, _, _ = x86_stores(ocode, our[0], None)
        line += ', PS2~ours %.2f, orig~ours %.2f' % (
            difflib.SequenceMatcher(None, key(oseq), key(ps2seq), autojunk=False).ratio(),
            difflib.SequenceMatcher(None, key(oseq), key(pcseq), autojunk=False).ratio())
    out(line)
    lim = None if all_stores else 60

    def cut(s):
        return s if lim is None or len(s) <= lim else s[:lim] + [('more', len(s) - lim)]
    out('     PS2 : ' + seq_str(cut(ps2seq), nm_ps2))
    out('     orig: ' + seq_str(cut(pcseq), nm_pc))
    if oseq is not None:
        out('     ours: ' + seq_str(cut(oseq)))
    # ---- inline helpers of the class
    cl = cls_of(f['name'])
    helpers = db.multidef.get(cl, [])
    if helpers:
        out('   %s inline helpers (PS2 multidef, %d):' % (cl, len(helpers)))
        for h in sorted(helpers, key=lambda h: h['name']):
            qs = db.ps2pc.get(h['addr'], [])
            out('     %-70s %s' % (h['name'][:70], ('PC copy ' + ' '.join('%#x' % q['pc'] for q in qs[:3])) if qs else 'no PC copy'))
    # ---- DWARF layout
    if layout and cl:
        try:
            dw = db.dwarf()
        except Exception as ex:
            dw = None
            out('   (DWARF unavailable: %s)' % ex)
        base = cl.split('::')[-1]
        if dw and base in dw.classes:
            import dwarf1
            L = []
            dwarf1.fmt_class(dw.classes[base], L)
            out('   DWARF layout:')
            for ln in L:
                if ln:
                    out('     ' + ln)
        elif dw:
            out('   DWARF layout: %s not in .debug (only types visible to Font.cpp / Loading Screens.cpp)' % base)
    return dict(pair=pr, inlined=inl, helpers=dict(helper_hits), ps2seq=ps2seq, pcseq=pcseq, ourseq=oseq, ps2frame=ps2frame,
                callees=[db.P.get(t, {}).get('name') for t in f.get('callees', [])])


# ---------------------------------------------------------------- validation (section 5 retro-test)

def validate(db):
    sink = []
    res = []

    def check(name, ok, detail=''):
        res.append(ok)
        print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, detail))

    d = dossier(db, 0x477170, sink.append, layout=False)
    lt = [n for n in d['callees'] if n and 'LoadTexture' in n]
    check('0x477170: three cRenderer::LoadTexture calls on PS2, behind a PC helper (0x4770d0)',
          len(lt) == 3 and d['helpers'].get(0x4770d0) == 3, '(%d calls, helpers %s)' % (
              len(lt), {'%#x' % k: v for k, v in d['helpers'].items()}))
    d = dossier(db, 0x4d2cb0, sink.append, layout=False)
    tb = [n for n in d['callees'] if n and 'cTextureBlends' in n and ('__ct' in n or 'cTextureBlends::cTextureBlends' in n)]
    check('0x4d2cb0: cTextureBlends constructor called on PS2, flagged inlined on PC',
          bool(tb) and any('cTextureBlends' in n for n in d['inlined']), str(tb[:1]))
    src = open(os.path.join(ROOT, 'src', 'occlusion.cpp'), encoding='utf-8', errors='replace').read()
    for a in (0x4d5cd0, 0x4d5da0):
        d = dossier(db, a, sink.append, layout=False)
        ps2 = [x for x in key(d['ps2seq']) if x != 'C']
        orig = [x for x in key(d['pcseq']) if x != 'C']
        # statement order of the landed source: `((sVec3*) p_out)[k] = v;` stores 12k, 12k+4, 12k+8; a chained
        # `p_out[i] = p_out[j] = ... = v;` stores right to left
        body = src.split('// FUNCTION: LEGORACERS2 %#x' % a)[1].split('\n}')[0]
        stmt = []
        for ln in body.splitlines():
            m = re.match(r'\s*\(\(sVec3\*\) p_out\)\[(\d+)\] =', ln)
            if m:
                stmt += [12 * int(m.group(1)) + k for k in (0, 4, 8)]
            elif re.match(r'\s*p_out\[', ln):
                stmt += [4 * int(i) for i in reversed(re.findall(r'p_out\[(\d+)\] =', ln))]
        r = difflib.SequenceMatcher(None, ps2, stmt, autojunk=False).ratio()
        h = lambda s: ' '.join('%x' % x if isinstance(x, int) else x for x in s)
        check('%#x: PS2 store order == landed statement order, original scrambled' % a,
              ps2 == stmt and orig != stmt, 'similarity %.2f\n       PS2  %s\n       src  %s\n       orig %s' % (
                  r, h(ps2), h(stmt), h(orig)))
    d = dossier(db, 0x4d46a0, sink.append, layout=False)
    check('0x4d46a0 (negative): no helper boundary shown', not d['inlined'], str(d['inlined'][:3]))
    print('%d/%d' % (sum(res), len(res)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--build', default=os.path.join(ROOT, 'build'))
    ap.add_argument('--db')
    ap.add_argument('--no-layout', action='store_true')
    ap.add_argument('--all-stores', action='store_true')
    ap.add_argument('--validate', action='store_true')
    a = ap.parse_args()
    db = Db(find_db(a.db), a.build)
    if a.validate:
        validate(db)
        return
    for x in a.addr:
        dossier(db, int(x, 16), layout=not a.no_layout, all_stores=a.all_stores)
        print()


if __name__ == '__main__':
    main()
