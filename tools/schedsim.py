#!/usr/bin/env python
"""schedsim.py - replay of c2's list scheduler (FUN_1073af90 / FUN_1073b176, VC6 SP5 c2.dll 12.00.8966) on the nodes
and edges that tools/schedlog.py logs (worker cmp11, 2026-11-17). Imported by schedlog.py / schedwhy.py.

replay(window, order=None, drop=(), add=()) -> list of node pointers in issue order.
  order: {ptr: pre-schedule index} override (what-if: another statement order)
  drop:  iterable of (from, to) edges to remove (what-if: no alias / no false dependence)
  add:   iterable of (from, to, latency) edges to add (what-if: the original had this dependence)
The model (read in c2.dll, notes/vc6_scheduling.md section 6): default /G5 row: issue width 2, 4 resource slots;
static priority (node +0x28), ready list sorted by priority descending then pre-schedule order ascending; a ready node
is issued in a cycle when its pairing class has free slots, its earliest cycle has come and no breakable predecessor
is about to become ready; the second node of a cycle must be pairable with the first (per-opcode table 0x107a0dd8);
after an fxch, a non-fp candidate is held while a ready x87 node could still pair with it (FUN_1073b500, /Ot).
"""
import os
import struct

_TAB = {}


def tables(bin_dir):
    if _TAB:
        return _TAB
    d = open(os.path.join(bin_dir, 'C2.DLL'), 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    secs = []
    for i in range(nsec):
        o = pe + 24 + opt + i * 40
        vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8)
        secs.append((base + va, max(vs, rs), ro))

    def rd(va, n):
        for a, sz, ro in secs:
            if a <= va < a + sz:
                return d[ro + va - a: ro + va - a + n]
        raise ValueError(hex(va))
    row = 2                                   # cpu 5 (default blend = /G5): max(cpu - 3, 0)
    _TAB['width'] = struct.unpack('<h', rd(0x107a0d40 + row * 2, 2))[0]
    _TAB['nslot'] = struct.unpack('<h', rd(0x107a0d50 + row * 2, 2))[0]
    sl = struct.unpack('<8h', rd(0x107a0d58 + row * 0x10, 16))
    _TAB['cap'] = [sl[i * 2] for i in range(4)] + [0] * 8
    _TAB['weights'] = struct.unpack('<8h', rd(0x107a0d98 + row * 0x10, 16))
    ops = {}
    for op in range(0x144):
        ops[op] = struct.unpack('<3I', rd(0x107a0dd8 + op * 12, 12))     # (latency, cycles, pairing kind)
    _TAB['ops'] = ops
    return _TAB


def _pairable(t, a, b):
    ops = t['ops']
    if a['fp']:
        A = (ops[a['op']][2] if a['op'] < 0x144 else 0x300) == 0x102
        B = b['op'] == 0x5f
    else:
        A = a['op'] < 0x144 and ops[a['op']][2] in (0, 0x100)
        B = b['op'] < 0x144 and ops[b['op']][2] in (0, 0x200)
    return A and B


def _x87hold(nodes, ready, rtime, cycle, last, prev, cand):
    """FUN_1073b500 first branch (/Ot: DAT_107ac0b4=1, DAT_10799218=2, DAT_107991f0=0): after an
    fxch (or an fp-pseudo of one) was issued, a candidate whose instruction class is not fp is held
    back while a ready x87 node could still issue within the next cycle."""
    if last is None:
        return False
    lop = nodes[last]['op']
    if not (lop == 0x5f or (lop == 0x162 and prev is not None and nodes[prev]['op'] == 0x5f)):
        return False
    cls = (nodes[cand].get('f0a', 0) >> 12) & 0xff
    if not ((1 << cls) & 0xe):
        return False
    return any(nodes[p].get('instr', 0) and (nodes[p].get('f0a', 0) & 0xf000) == 0x4000
               and rtime[p] <= cycle + 1 for p in ready)


def replay(w, t, order=None, drop=(), add=(), x87hold=True):
    nodes = w['nodes']
    order = order or {p: nodes[p]['order'] for p in nodes}
    drop = set(drop)
    edges = [(f, to, lat, f16) for (f, to, fl, lat, f16) in w['edges']
             if f in nodes and to in nodes and (f, to) not in drop]
    edges += [(f, to, lat, 0) for (f, to, lat) in add]
    preds = {p: [] for p in nodes}
    succs = {p: [] for p in nodes}
    for e in edges:
        succs[e[0]].append(e)
        preds[e[1]].append(e)
    npred = {p: len(preds[p]) for p in nodes}
    n24 = {p: sum(1 for e in preds[p] if e[3] & 0x1f) for p in nodes}
    rtime = {p: 0 for p in nodes}
    done = set()
    key = lambda p: (-nodes[p]['pri'], order[p])     # noqa: E731
    ready = sorted((p for p in nodes if npred[p] == n24[p]), key=key)
    slots = [0] * 12
    cap = t['cap']
    nslot, width = t['nslot'], t['width']
    fmul = 0
    out = []
    cycle = 0
    guard = 0
    last = prev = None
    while len(out) < len(nodes) and guard < 5000:
        guard += 1
        picked = []
        k = 0
        while k < width:
            chosen = None
            for p in ready:
                n = nodes[p]
                cls = n['f39'] & 7
                # pairing function 0x1073b3e0
                if n['op'] == 0x46 and fmul > 0:
                    continue
                if cls >= nslot:
                    if not all(slots[i] < cap[i] for i in range(nslot)):
                        continue
                    s = 0
                elif k == 0:
                    if not (slots[cls] < cap[cls] and slots[cls + 1] < cap[cls + 1]):
                        continue
                    s = cls
                else:
                    if not _pairable(t, nodes[picked[0]], n):
                        continue
                    s = cls + 1
                # FUN_1073b4a8: a breakable predecessor is about to be ready
                if npred[p] != 0 and any((e[3] & 0x1f) > 0xf and e[0] not in done and npred[e[0]] == n24[e[0]] and
                                         rtime[e[0]] <= cycle + 1 for e in preds[p]):
                    continue
                # FUN_1073b500: hold a non-fp candidate after an fxch while an x87 node can still pair
                if x87hold and _x87hold(nodes, ready, rtime, cycle, last, prev, p):
                    continue
                u = slots[s] if slots[s] >= 1 else 0
                if rtime[p] <= cycle + u:
                    chosen = (p, s, u)
                    break
            if chosen is None:
                break
            p, s, u = chosen
            ready.remove(p)
            done.add(p)
            nodes[p]['_slot'] = s
            out.append(p)
            picked.append(p)
            prev = last
            last = p
            for e in succs[p]:
                to = e[1]
                tt = e[2] + u + cycle
                if rtime[to] < tt:
                    rtime[to] = tt
                was = npred[to] == n24[to]
                if e[3] & 0x1f:
                    n24[to] -= 1
                npred[to] -= 1
                if not was and npred[to] == n24[to] and to not in done and to not in ready:
                    ready.append(to)
                    ready.sort(key=key)
            k += 1
        for p in picked:
            s = nodes[p]['_slot']
            if slots[s] < 0:
                slots[s] = 0
            op = nodes[p]['op']
            slots[s] += t['ops'][op][1] if op < 0x144 else 0
            if op == 0x46:
                fmul = 2
        cycle += 1
        for i in range(nslot):
            slots[i] -= 1
        fmul -= 1
    return out
