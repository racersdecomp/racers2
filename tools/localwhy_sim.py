"""localwhy_sim.py - simulation / verdict part of localwhy.py (imported by it; `--selftest` checks the replay)."""
import re
import reglog as rl

SCR = ('eax', 'ecx', 'edx')
RN = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 6: 'ebp', 7: 'esi', 8: 'edi'}


def prepare(defs):
    """ours' observed state per rr def: skipped-busy, skipped-conflict, taken; busy translated to the original."""
    holder = {}
    for x in defs:
        d = x['d']
        x['busy_u'] = {RN.get(r) for r in d.get('busy') or []}
        x['busy_o'] = set()
        for r in x['busy_u']:
            h = holder.get(r)
            x['busy_o'].add(h['orig'] if (h is not None and h['orig']) else r)
        x['conflict'] = set()
        if x['path'] == 'rr':
            order = [SCR[(d['cur'] + k) % 3] for k in range(3)]
            taken = x['reg']
            skipped = order[:order.index(taken)] if taken in order else order
            x['conflict'] = {r for r in skipped if r not in x['busy_u']}
        if x['reg'] in SCR:
            holder[x['reg']] = x


def reach(c, oreg, x):
    """can the rotation from cursor index c give oreg for def x? -> None (no) or the list of registers that had to be
    skipped although ours never examined them (assumed conflicts)."""
    assumed = []
    for k in range(3):
        r = SCR[(c + k) % 3]
        if r == oreg:
            return assumed
        if r in x['conflict'] or r in x['busy_o']:
            continue
        if r == x['reg']:
            return None             # ours shows r free and eligible for this temp: the rotation would stop here
        assumed.append(r)           # never examined by ours: may be a conflict
    return None


def simulate(defs):
    """pinned replay of the original: its cursor is re-pinned after every rr def whose original register is known."""
    oc = 0
    events = []
    last_pin = None
    for i, x in enumerate(defs):
        x['oc'] = None
        x['need'] = None
        if x['path'] == 'pre':
            continue
        if x['path'] == 'hint':
            if x['orig'] and x['orig'] != x['reg']:
                events.append(('hint', i, last_pin))
                if x['orig'] in SCR:
                    oc = (SCR.index(x['orig']) + 1) % 3
                    last_pin = i
            continue
        if x['path'] != 'rr':
            continue
        x['oc'] = oc
        oreg = x['orig']
        if oreg in SCR:
            r = reach(oc, oreg, x)
            if r is None:
                need = [k for k in (1, 2) if reach((oc + k) % 3, oreg, x) is not None]
                x['need'] = need
                events.append(('rot' if need else 'conflict', i, last_pin))
            elif r:
                x['assumed'] = r
            oc = (SCR.index(oreg) + 1) % 3
            last_pin = i
        else:
            if oc == x['d']['cur']:
                oc = (SCR.index(x['reg']) + 1) % 3 if x['reg'] in SCR else oc
            else:
                skip = x['conflict'] | x['busy_o']
                for k in range(3):
                    r = SCR[(oc + k) % 3]
                    if r not in skip:
                        oc = (oc + k + 1) % 3
                        break
    return events


def show(defs, line0, events, show_all):
    star = {e[1] for e in events}
    idx = range(len(defs))
    if not show_all and events:
        lo = max(0, min(star) - 10)
        hi = min(len(defs), max(star) + 6)
        idx = range(lo, hi)
    elif not show_all:
        idx = []
    print('%-4s %-6s %-44s %-5s %-4s %-4s %-5s %-5s %s' % ('#', 'line', 'IL (our local pass, IL order)', 'path', 'ours',
                                                         'orig', 'cur', 'ocur', 'notes'))
    for i in idx:
        x = defs[i]
        d = x['d']
        mark = '!' if i in star else '*' if (x['orig'] and x['orig'] != x['reg']) else ' '
        notes = []
        if x.get('need'):
            notes.append('NEEDS +%s step(s)' % '/'.join(map(str, x['need'])))
        if x.get('assumed'):
            notes.append('assumes %s conflict' % ','.join(x['assumed']))
        if x['conflict']:
            notes.append('conflict=' + ','.join(sorted(x['conflict'])))
        if x['busy_o']:
            notes.append('busy(o)=' + ','.join(sorted(x['busy_o'])))
        print('%s%-3d %-6s %-44s %-5s %-4s %-4s %-5s %-5s %s' % (
            mark, i, line0 + x['line'], rl.ins_text(x['e'])[:44], x['path'], x['reg'], x['orig'] or '?',
            SCR[d['cur']] if x['path'] == 'rr' and d['cur'] < 3 else '',
            SCR[x['oc']] if x.get('oc') is not None else '', '  '.join(notes)))


def window(defs, a, b):
    lo = (a + 1) if a is not None else 0
    more = [(i, defs[i]) for i in range(lo, b) if defs[i]['path'] in ('pre', 'hint')]
    # the pinning temp itself may be a no-step value in the original (global / hinted) with the same register
    fewer = [(i, defs[i]) for i in range(lo - 1 if a is not None else 0, b) if defs[i]['path'] == 'rr']
    return lo, more, fewer


GV = re.compile(r'^(eax|ecx|edx)$|^t\d+=(eax|ecx|edx)$')


def global_values(defs, evs, a, b, line0):
    """instructions between defs a and b (IL order) that write a scratch register without a local-pass definition:
    values of the GLOBAL pass (named variables, inline parameters, forwarded stores) - no rotation step in ours."""
    lo = defs[a]['ev'] if a is not None else 0
    out = []
    for e in evs[lo + 1:defs[b]['ev']]:
        if e.get('t') != 'ins' or e['defs'] or e['op'] == 0xe:
            continue
        if any(GV.match(d) for d in e['dsts']):
            out.append('L%d %s' % (line0 + e['line'], rl.ins_text(e)[:40]))
    return out


def blocks(evs):
    """IL blocks of the local-pass walk: runs of instructions ending at jcc / jmp / return (op 0x19e)."""
    out, cur = [], []
    for k, e in enumerate(evs):
        if e.get('t') != 'ins':
            continue
        cur.append(k)
        if e['op'] in (0xf, 0x10, 0x19e):
            out.append((cur, e['op']))
            cur = []
    if cur:
        out.append((cur, None))
    return out


def exit_temps(defs, evs, i, line0):
    """C1 limit: rr temps that come AFTER def i in IL block order but sit in a block that ends in a return (an exit
    written as the tail of a nested if); written as a guard, that block would come earlier."""
    if evs is None:
        return []
    byev = {x['ev']: (j, x) for j, x in enumerate(defs)}
    out = []
    for ks, op in blocks(evs):
        if op != 0x19e:
            continue
        for k in ks:
            if k in byev and k > defs[i]['ev'] and byev[k][1]['path'] == 'rr':
                j, y = byev[k]
                out.append('#%d L%d %s=%s' % (j, line0 + y['line'], rl.ins_text(y['e'])[:30], y['reg']))
    return out


RESULT = {}


def verdict(defs, events, line0, ndiff_sites, evs=None):
    RESULT.clear()
    RESULT['events'] = []
    if not events and not ndiff_sites:
        print('VERDICT: NO-SCRATCH-DIFF: no listing scratch definition differs from the original')
        RESULT['verdict'] = 'NO-SCRATCH-DIFF'
        return 'none'
    if not events:
        print('VERDICT: NOT-LOCAL: no local-pass temporary needs another cursor (%d of %d temps mapped, %d listing '
              'scratch defs differ). The diff is in the global pass / post-pass / scheduler / operand order.' % (
                  sum(1 for x in defs if x['orig']), len(defs), ndiff_sites))
        RESULT['verdict'] = 'NOT-LOCAL'
        return 'not-local'
    out = []
    for kind, i, last in events:
        x = defs[i]
        where = 'line %d' % (line0 + x['line'])
        lo, more, fewer = window(defs, last, i)
        span = 'lines %d..%d' % (line0 + defs[lo]['line'] if lo < len(defs) else 0, line0 + x['line'])
        if kind == 'hint':
            print('EVENT hint #%d (%s): ours took the hint %s, the original has %s -> in the original this temp had no '
                  'usable hint (copy source / lea base differs, or the hint register busy / crossed by a precoloured '
                  'use) and took a rotation step' % (i, where, x['reg'], x['orig']))
            out.append('hint')
            RESULT['events'].append(dict(kind='hint', line=line0 + x['line'], il=rl.ins_text(x['e'])[:40]))
        elif kind == 'conflict':
            print("EVENT conflict #%d (%s): original %s unreachable from any cursor given ours' busy/conflict state "
                  '-> the original temp has a different busy / precolour set (range crosses another precoloured '
                  'register, or another temp still live)' % (i, where, x['orig']))
            out.append('conflict')
            RESULT['events'].append(dict(kind='conflict', line=line0 + x['line'], il=rl.ins_text(x['e'])[:40]))
        else:
            k = x['need']
            txt = {1: 'ONE MORE step (or two fewer)', 2: 'ONE FEWER step (or two more)'}
            print('EVENT rotation #%d (%s, %s): original cursor = ours-model %s -> the original has %s in %s '
                  '(after #%s)' % (i, where, rl.ins_text(x['e'])[:36], '/'.join('+%d' % j for j in k),
                                    ' or '.join(txt[j] for j in k), span, last))
            print('   no-step values in the window (pre/hint; an extra step could be one of these, or a value of the '
                  'global pass): ' + (', '.join('#%d L%d %s %s' % (j, line0 + y['line'], y['path'],
                                                                   rl.ins_text(y['e'])[:30]) for j, y in more) or 'none'))
            print('   rr steps in the window (a missing step could be one of these): ' + (', '.join(
                '#%d L%d %s' % (j, line0 + y['line'], rl.ins_text(y['e'])[:30]) for j, y in fewer) or 'none'))
            if evs is not None:
                g = global_values(defs, evs, last, i, line0)
                print('   global-pass values written to a scratch register in the window (a one-use temp in the '
                      'original would be an extra step): ' + ('; '.join(g) or 'none'))
            ex = exit_temps(defs, evs, i, line0) if 1 in k else []
            if ex:
                print('   rr temps in return blocks LATER in IL order (a guard exit would move them before the event, '
                      'C1): ' + ', '.join(ex))
            out.append('rot+%s' % '/'.join(map(str, k)))
            RESULT['events'].append(dict(kind='rot+%s' % '/'.join(map(str, k)), line=line0 + x['line'],
                                         il=rl.ins_text(x['e'])[:40], lo=line0 + defs[lo]['line'] if lo < len(defs) else 0,
                                         more=[(line0 + y['line'], rl.ins_text(y['e'])[:40]) for j, y in more],
                                         fewer=[(line0 + y['line'], rl.ins_text(y['e'])[:40]) for j, y in fewer],
                                         glob=global_values(defs, evs, last, i, line0) if evs is not None else [],
                                         exits=ex))
    RESULT['verdict'] = 'LOCAL ' + ' '.join(out)
    print('VERDICT: LOCAL %s (first event #%d line %d)' % (' '.join(out), events[0][1], line0 + defs[events[0][1]]['line']))
    return out[0]


def selftest():
    """synthetic: three round-robin temps, ours eax ecx edx (cursor 0 1 2), the original eax EDX eax -> the replay
    must report exactly one event, a rotation of +1 at the second temp."""
    def mk(cur, reg, orig):
        return dict(path='rr', reg=reg, orig=orig, d=dict(cur=cur, busy=[]), line=1, e=None)
    defs = [mk(0, 'eax', 'eax'), mk(1, 'ecx', 'edx'), mk(2, 'edx', 'eax')]
    prepare(defs)
    ev = simulate(defs)
    ok = [(k, i) for k, i, _ in ev] == [('rot', 1)] and defs[1]['need'] == [1]
    print('synthetic rotation: events %s need %s : %s' % (ev, defs[1]['need'], 'OK' if ok else 'FAIL'))
    print('SELFTEST', 'PASS' if ok else 'FAIL')
    return 0 if ok else 1


if __name__ == '__main__':
    import sys
    if '--selftest' in sys.argv:
        sys.exit(selftest())
    print('localwhy_sim.py: library of tools/localwhy.py (cursor replay + verdict); nothing to run on its own.\n'
          'usage: python tools/localwhy_sim.py --selftest   (synthetic check of the rotation replay)\n'
          '       python tools/localwhy.py --help            (the tool)')
    sys.exit(0 if ('-h' in sys.argv or '--help' in sys.argv) else 2)
