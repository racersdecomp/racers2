"""framereal.py (fsp1, 2026-12-02): which "frame" rows have REAL stack-slot differences (rule FRS-1).

usage: python tools/framereal.py 0xADDR [0xADDR ...]       # unit found from the // FUNCTION: marker in src/
       python tools/framereal.py --file LIST.txt            # one 0xADDR per line (# comments allowed)

Runs `slotorder.py UNIT --fn ADDR --orig` per row and classifies it from the per-offset lines:
  ARTEFACT  every offset's final-code count (`fin`, ours, last cmp.sh build) equals the original's and the frame size
            matches: the slots hold the same values; the scanner's FRAME bytes are displacement knock-ons of push depth,
            scheduling or a slot-ORDER difference elsewhere. `ours in` = inside our aggregate above, NOT a register.
  COUNT     at least one offset with fin != orig (starred): one side reads/writes that dword more often = a real
            spill-vs-register (or CSE) difference.  Lists them as off:orig/fin (fin > orig = ours spills more).
  FRAMESIZE the frame sizes differ (a missing/extra object): fix that first (slotorder --solve, FR rules).
  ?         slotorder could not model the function.
Needs a prior cmp.sh build (fin comes from build/LEGORacers2.exe).
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LINE = re.compile(r'^\s+(-?\d+)\s+orig refs\s+(\d+)\s+\(\d+ B\)\s+fin\s+(\d+)(\*?)')
HEAD = re.compile(r'ORIGINAL 0x[0-9a-f]+: \w+ frame (0x[0-9a-f]+) \(ours (0x[0-9a-f]+)\)')


def unit_of(addr):
    pat = re.compile(r'//\s*(FUNCTION|STUB|LIBRARY):\s*LEGORACERS2\s+' + re.escape(addr) + r'\b', re.I)
    for fn in sorted(os.listdir(os.path.join(ROOT, 'src'))):
        if fn.endswith('.cpp'):
            p = os.path.join(ROOT, 'src', fn)
            with open(p, encoding='latin-1') as f:
                if pat.search(f.read()):
                    return 'src/' + fn
    return None


def classify(addr):
    unit = unit_of(addr)
    if not unit:
        return addr, '?', 'no unit'
    out = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'slotorder.py'), unit, '--fn', addr, '--orig'],
                         cwd=ROOT, capture_output=True, text=True).stdout
    h = HEAD.search(out)
    if not h:
        return addr, '?', unit
    diffs = []
    for line in out.splitlines():
        m = LINE.match(line)
        if m and m.group(2) != m.group(3):
            diffs.append('%s:%s/%s' % (m.group(1), m.group(2), m.group(3)))
    if h.group(1) != h.group(2):
        return addr, 'FRAMESIZE', '%s orig %s ours %s' % (unit, h.group(1), h.group(2))
    return addr, ('COUNT' if diffs else 'ARTEFACT'), unit + ('  ' + ' '.join(diffs) if diffs else '')


CALLEE = ('ebx', 'esi', 'edi', 'ebp')
MOVREG = re.compile(r'^mov (e[bs][xip]|edi), dword ptr \[(esp|ebp) ([+-]) (0x[0-9a-f]+|\d+)\]$')


def reload_after_call(insns):
    """FRS-2 signature: `mov R, [stack]` right after a call, R callee-saved (a call never clobbers it), the slot also
    stored from R somewhere = a register range c2 split around the call: the value lives in R AND a stack home."""
    hits = []
    stored = set((t.split('], ')[1], tuple(o)) for a, t, o in insns
                 if t.startswith('mov dword ptr [') and o and t.split('], ')[-1] in CALLEE)
    for k in range(1, len(insns)):
        a, t, o = insns[k]
        if insns[k - 1][1].startswith('call') and o:
            m = MOVREG.match(t)
            if m and m.group(1) in CALLEE and (m.group(1), tuple(o)) in stored:
                hits.append('%x:%s' % (a, m.group(1)))
    return hits


def scan_spills():
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import slotlib as sl
    ours_exe = os.path.join(sl.builddir.default(), 'LEGORacers2.exe')
    rows = []
    for addr, rj in sorted(sl.reccmp().items()):
        if not rj.get('recomp') or float(rj.get('matching', 0)) >= 1.0:
            continue
        try:
            oi = sl.insn_offsets(addr)[0]
            ri = sl.insn_offsets(int(rj['recomp'], 16), ours_exe)[0]
        except Exception:
            continue
        ho, hr = reload_after_call(oi), reload_after_call(ri)
        if len(ho) != len(hr):
            rows.append((addr, rj.get('name', '?'), float(rj['matching']) * 100, ho, hr))
    for addr, name, sc, ho, hr in rows:
        side = 'ORIG-SPILLS' if len(ho) > len(hr) else 'OURS-SPILLS'
        print('0x%x %-11s %6.2f %-45s orig %s ours %s' % (addr, side, sc, name[:45], ' '.join(ho) or '-',
                                                          ' '.join(hr) or '-'))
    print('# %d rows differ in callee-saved reload-after-call spills (%d orig-spills)'
          % (len(rows), sum(1 for r in rows if len(r[3]) > len(r[4]))))
    return 0


def main(argv):
    addrs = []
    if argv[:1] == ['--spills']:
        return scan_spills()
    if argv[:1] == ['--file']:
        with open(argv[1]) as f:
            addrs = [l.split()[0] for l in f if l.strip() and not l.startswith('#')]
    else:
        addrs = argv
    if not addrs:
        print(__doc__)
        return 2
    tally = {}
    for a in addrs:
        a = a.lower()
        addr, cls, info = classify(a)
        tally[cls] = tally.get(cls, 0) + 1
        print('%-10s %-9s %s' % (addr, cls, info))
    print('# ' + '  '.join('%s %d' % kv for kv in sorted(tally.items())))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
