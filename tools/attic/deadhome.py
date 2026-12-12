"""deadhome.py (dsv1, 2026-12-06): find DEAD HOME STORES = a register stored to a stack slot that nothing else in the
function references (no load, no lea, no other store). Signature of the FR-16 dead-store variant (0x401490): c2 gave a
split / starved range a home, stored it at the definition and forwarded the only reload (`mov edx,eax`), so the store
is all that is left of the home. framereal --spills (reload after a call) does not see these.

usage: python tools/deadhome.py                 # every function below 100% in build/reccmp.json: rows where the
                                                # ORIGINAL has more dead home stores than ours (and the reverse)
       python tools/deadhome.py 0xADDR [...]    # per-function detail: each dead store, original and ours
       python tools/deadhome.py --all           # also list rows where both sides have the same count

Columns: addr, side (ORIG-DEAD = the original has a dead store ours lacks; OURS-DEAD the reverse), score, name, the
original's dead stores `va:[entry-rel off]<-reg`, ours. Offsets are relative to esp at function entry (esp frames;
locals negative, parameters >= +4) or to ebp (ebp frames). Only dword `mov [slot], reg` stores count; a slot is dead
when no other instruction of the function touches any byte of it. Parameter slots count too (c2 reuses an unused
parameter's slot as a home: 0x401490 `result`), shown as `p+off`. A trailing `*` = the store is part of a run of
stores to the neighbouring dwords (+-4) within 8 instructions: an aggregate fill read through a pointer (false positive);
the summary scan counts only unstarred stores. A slot whose own dword is lea'd is skipped.
Needs a prior cmp.sh build (ours from build/LEGORacers2.exe).
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

STORE = re.compile(r'^mov dword ptr \[(esp|ebp)[^\]]*\], (e[a-ds][xip]|e[sd]i|ebp)$')


JMP = re.compile(r'^(j\w+) (0x[0-9a-f]+)$')


def _succ(insns, idx):
    """successor lists by instruction index (fall-through + direct jump target; ret / jmp reg end a path)."""
    at = {a: k for k, (a, t, o) in enumerate(insns)}
    succ = []
    for k, (a, t, o) in enumerate(insns):
        s = []
        m = JMP.match(t)
        mn = t.split(' ')[0]
        if mn == 'ret' or (mn == 'jmp' and not m):
            succ.append(s)
            continue
        if m and int(m.group(2), 16) in at:
            s.append(at[int(m.group(2), 16)])
        if mn != 'jmp' and k + 1 < len(insns):
            s.append(k + 1)
        succ.append(s)
    return succ


def dead_stores(insns, slotwide=False):
    """[(va, off, reg)] for every dword register store `mov [slot], reg` whose value is never read: on every path
    from it the slot is overwritten (dword store) or the function returns before any instruction touches it.
    A slot whose address is taken (lea) anywhere is skipped. slotwide=True: the old test (no other reference
    to the slot anywhere in the function)."""
    touch = {}
    lea = set()
    for k, (a, t, offs) in enumerate(insns):
        for off, size in offs:
            if size == 0:
                lea.add(off)
            for b in range(off, off + max(size, 4)):
                touch.setdefault(b, set()).add(k)
    succ = _succ(insns, None)
    out = []
    for k, (a, t, offs) in enumerate(insns):
        m = STORE.match(t)
        if not m or len(offs) != 1 or offs[0][1] != 4:
            continue
        off = offs[0][0]
        if any(off - 3 <= l <= off + 3 for l in lea):
            continue
        others = set()
        for b in range(off, off + 4):
            others |= touch.get(b, set())
        others.discard(k)
        if slotwide:
            if not others:
                out.append((a, off, m.group(2)))
            continue
        live = False
        seen = set()
        work = list(succ[k])
        while work and not live:
            j = work.pop()
            if j in seen:
                continue
            seen.add(j)
            if j in others:
                jt, jo = insns[j][1], insns[j][2]
                if STORE.match(jt) or re.match(r'^mov dword ptr \[(esp|ebp)[^\]]*\], (0x[0-9a-f]+|\d+)$', jt):
                    if len(jo) == 1 and jo[0] == (off, 4):
                        continue          # killed on this path
                live = True
                break
            work.extend(succ[j])
        if not live:
            near = insns[max(0, k - 8):k + 9]
            agg = any(len(o2) == 1 and o2[0][0] in (off - 4, off + 4) and t2.startswith('mov ')
                      and t2.split(',')[0].startswith('mov dword ptr [') for a2, t2, o2 in near)
            out.append((a, off, m.group(2) + ('*' if agg else '')))
    return out


def fmt(rows):
    return ' '.join('%x:[%s%d]<-%s' % (a, 'p+' if off > 0 else '', off, r) for a, off, r in rows) or '-'


def main(argv):
    import slotlib as sl
    import builddir
    ours_exe = os.path.join(builddir.default(), 'LEGORacers2.exe')
    rc = sl.reccmp()
    show_all = '--all' in argv
    addrs = [int(x, 16) for x in argv if x.startswith('0x')]
    if addrs:
        for addr in addrs:
            rj = rc.get(addr, {})
            oi = sl.insn_offsets(addr)[0]
            do = dead_stores(oi)
            print('0x%x %s %.2f' % (addr, rj.get('name', '?'), 100 * float(rj.get('matching', 0))))
            print('  orig: %s' % fmt(do))
            if rj.get('recomp'):
                ri = sl.insn_offsets(int(rj['recomp'], 16), ours_exe)[0]
                print('  ours: %s' % fmt(dead_stores(ri)))
        return 0
    rows = []
    for addr, rj in sorted(rc.items()):
        if not rj.get('recomp') or float(rj.get('matching', 0)) >= 1.0:
            continue
        try:
            do = dead_stores(sl.insn_offsets(addr)[0])
            dr = dead_stores(sl.insn_offsets(int(rj['recomp'], 16), ours_exe)[0])
        except Exception:
            continue
        do = [r for r in do if not r[2].endswith('*')]
        dr = [r for r in dr if not r[2].endswith('*')]
        if len(do) != len(dr) or (show_all and do):
            side = 'ORIG-DEAD' if len(do) > len(dr) else 'OURS-DEAD' if len(dr) > len(do) else 'SAME'
            rows.append((addr, side, 100 * float(rj['matching']), rj.get('name', '?'), do, dr))
    for addr, side, sc, name, do, dr in rows:
        print('0x%x %-9s %6.2f %-40s orig %s | ours %s' % (addr, side, sc, name[:40], fmt(do), fmt(dr)))
    print('# %d rows: %d ORIG-DEAD, %d OURS-DEAD' % (len(rows), sum(r[1] == 'ORIG-DEAD' for r in rows),
                                                     sum(r[1] == 'OURS-DEAD' for r in rows)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
