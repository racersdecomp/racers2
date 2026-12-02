#!/usr/bin/env python
"""rrsweep.py - run the local-pass CURSOR-SHIFT trial (tools/knot.py shift) over the non-exact rows and rank the hits
(rr1, 2026-11-30).

  python tools/rrsweep.py --out DIR [--max-seconds 540] [--per-row 150] [--rows 0xA,0xB] [--min-lines 1] [--jobs 6]
  python tools/rrsweep.py --out DIR --report [--md FILE]
  python tools/rrsweep.py --list                      the prefilter ranking only (no c2 runs)

Why: c2's local pass gives block-local temporaries eax / ecx / edx ROUND ROBIN from one per-function cursor, so one
temporary more or fewer in our IL rotates every later scratch register (fx15: 0x41dec0 93.52 -> 100 by writing three
`?:` values as if/else named locals). `knot.py shift` finds the definition where the original's cursor is one step
ahead / behind and the score a shift there gives; this driver runs it on every row that has scratch-register residue.

Rows: notes/progress/census.json (non-exact rows; the main checkout's copy when the worktree has none).
Prefilter (free, from build/reccmp.json): REG diff sites (tools/diffsites.py) whose differing registers are all
eax / ecx / edx = "scratch lines"; rows are visited by scratch lines, most first; rows with fewer than --min-lines are
not run. Resumable: one DIR/<addr>.json per finished row, so rerun the same command until it prints `sweep done`.
--report: ranked table (gain first): row, events (definition K, direction, regions, source window) and the candidate
construct read from the window's source lines. A hit is a FORCED-decision result: the source form still has to be
found (levers: notes/state_of_the_art.md "CURSOR SHIFT"), and the forced score is an upper bound for that one event.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
SCR = {'eax', 'ecx', 'edx'}


def census_path():
    for p in (os.path.join(ROOT, 'notes', 'progress', 'census.json'),
              os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2', 'notes', 'progress', 'census.json')):
        if os.path.exists(p):
            return p
    sys.exit('rrsweep: no notes/progress/census.json (run tools/census.py or pass --census)')


def scratch_lines(entry, addr, DS):
    """diff lines in REG sites whose differing registers are all scratch registers, and all REG lines"""
    n = tot = 0
    for s in DS.sites_of(entry, addr):
        if s['cls'] != 'REG':
            continue
        tot += s['n']
        diff = set()
        for o, r in zip(s['O'], s['R']):
            ro, rr = [DS.top(x) for x in DS.REGRE.findall(o)], [DS.top(x) for x in DS.REGRE.findall(r)]
            if len(ro) != len(rr):
                diff.add('?')
                continue
            for x, y in zip(ro, rr):
                if x != y:
                    diff.update((x, y))
        if diff and diff <= SCR:
            n += s['n']
    return n, tot


def rows(a):
    import diffsites as DS
    cen = json.load(open(a.census or census_path()))['rows']
    js = {e['address']: e for e in json.load(open(os.path.join(ROOT, 'build', 'reccmp.json')))['data']}
    want = set(x.lower() for x in a.rows.split(',')) if a.rows else None
    out = []
    for r in cen:
        e = js.get(r['addr'])
        if e is None or float(e.get('matching', 1)) >= 1.0 or not e.get('diff'):
            continue
        if want and r['addr'].lower() not in want:
            continue
        try:
            n, tot = scratch_lines(e, int(r['addr'], 16), DS)
        except Exception:      # pylint: disable=broad-except
            n, tot = 0, 0
        out.append(dict(addr=r['addr'], unit=r['unit'], name=r.get('name', ''), score=float(e['matching']) * 100,
                        scratch=n, reg=tot, size=r.get('size', 0)))
    out.sort(key=lambda x: (-x['scratch'], -x['reg'], x['addr']))
    return out


CONSTRUCTS = [
    (r'\?[^;]*:', '`?:` value (constant arms = branchless select: one step; if/else into a named local = none)'),
    (r'\(\s*[^()]*(?:!=|==)[^()]*\)\s*[-+*|&]', 'comparison used as a value (`(c != 0) + k`: one step; if/else local: none)'),
    (r'\(\s*(?:int|char|bool)\s*\)\s*\(?[^;]*(?:!=|==|<|>)', 'comparison cast to a value (setcc temp: one step)'),
    (r'\bbool\s+\w+\s*=', 'bool local from a comparison (setcc temp: one step)'),
    (r'\w(?:\+\+|--)\s*[,)\]]', 'post-increment inside an argument / subscript (one step + a busy skip; pre-increment or a separate statement: none)'),
    (r'(?:&\s*\w+\)|&\s*\w+)\s*==\s*', '`(x & k) == k` instead of a plain mask test (one step, LP2)'),
    (r'!\s*\w[\w.>-]*\s*[,)]', '`!x` used as a value (one step)'),
]


def construct(unit, l0, l1, step):
    try:
        src = open(os.path.join(ROOT, 'src', unit), encoding='latin-1').read().split('\n')
    except OSError:
        return ''
    found = []
    for ln in range(max(1, l0), min(len(src), l1) + 1):
        t = src[ln - 1].split('//')[0]
        for pat, text in CONSTRUCTS:
            if re.search(pat, t) and text not in [f[1] for f in found]:
                found.append((ln, text))
    if found:
        return '; '.join('L%d %s' % f for f in found)
    return ('no step-taking spelling in the window: the original has an EXTRA temporary here (a one-use value our '
            'source names / caches, or a value our source keeps in a named local)' if step == 1 else
            'no `?:` / compare-as-value in the window: look for a value spelled out at each use (name it, LP4), a '
            'free call that is a member call (LP1), or a one-use local initialised by a select')


def report(a):
    res = []
    for f in sorted(os.listdir(a.out)):
        if re.match(r'0x[0-9a-f]+\.json$', f):
            res.append(json.load(open(os.path.join(a.out, f))))
    meta = {r['addr']: r for r in rows(a)} if os.path.exists(os.path.join(ROOT, 'build', 'reccmp.json')) else {}
    hits = [r for r in res if r.get('events')]
    hits.sort(key=lambda r: -(r['cur'] - r['base']))
    L = ['# rrsweep: cursor-shift hits (%d rows run, %d with a gain, %d failed / timed out)' % (
        len(res), len(hits), sum(1 for r in res if r.get('error'))), '',
        '| row | unit | base -> forced | event (cursor K value) | wants | regions (diff lines before>after) | '
        'source lines | candidate construct |', '|---|---|---|---|---|---|---|---|']
    for r in hits:
        unit, addr = r['target'].split(':')
        for i, e in enumerate(r['events']):
            ln = e.get('lines') or (0, 0)
            L.append('| %s | %s | %s | cursor %d %d (%+.2f) | %s | %s | %s | %s |' % (
                (addr + ' ' + meta.get(addr, {}).get('name', '')) if not i else '', unit if not i else '',
                ('%.2f -> %.2f' % (r['base'], r['cur'])) if not i else '',
                e['k'], e['value'], e['gain'], 'one MORE step' if e['step'] == 1 else 'one FEWER step',
                ' '.join('%s(%d>%d)' % tuple(x) for x in e['regions'][:6]) + (' ...' if len(e['regions']) > 6 else ''),
                ('%d..%d' % tuple(ln)) if ln[0] else '?', construct(unit, ln[0], ln[1], e['step']) if ln[0] else ''))
    L += ['', 'No gain (%d rows): %s' % (len(res) - len(hits) - sum(1 for r in res if r.get('error')),
                                        ' '.join(r['target'].split(':')[1] for r in res if not r.get('events') and not r.get('error'))),
          '', 'Failed / timed out: %s' % (' '.join('%s(%s)' % (r['target'].split(':')[1], r['error'][:30]) for r in res if r.get('error')) or '-')]
    text = '\n'.join(L)
    if a.md:
        open(a.md, 'w', encoding='utf-8').write(text + '\n')
    print(text)
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out')
    ap.add_argument('--census')
    ap.add_argument('--rows', help='comma-separated addresses (default: every non-exact census row)')
    ap.add_argument('--min-lines', type=int, default=1, help='minimum scratch-register diff lines to run a row')
    ap.add_argument('--max-seconds', type=float, default=540, help='time box of this invocation (resume by rerunning)')
    ap.add_argument('--per-row', type=float, default=150, help='search time box per row (knot.py shift --max-seconds)')
    ap.add_argument('--grid', type=int, default=10)
    ap.add_argument('--max-events', type=int, default=3)
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--report', action='store_true')
    ap.add_argument('--md', help='--report: also write the table to this file')
    a = ap.parse_args()
    if a.report:
        return report(a)
    rs = rows(a)
    if a.list:
        for r in rs:
            print('%s %-22s %6.2f scratch %3d reg %3d  %s' % (r['addr'], r['unit'], r['score'], r['scratch'], r['reg'], r['name']))
        print('%d non-exact rows, %d with scratch-register lines' % (len(rs), sum(1 for r in rs if r['scratch'] >= a.min_lines)))
        return 0
    if not a.out:
        ap.error('--out DIR is required')
    a.out = os.path.abspath(a.out)
    os.makedirs(a.out, exist_ok=True)
    todo = [r for r in rs if r['scratch'] >= a.min_lines and not os.path.exists(os.path.join(a.out, r['addr'] + '.json'))]
    print('rrsweep: %d rows to run (%d non-exact, %d done before)' % (
        len(todo), len(rs), sum(1 for r in rs if os.path.exists(os.path.join(a.out, r['addr'] + '.json')))), flush=True)
    t0 = time.time()
    for r in todo:
        left = a.max_seconds - (time.time() - t0)
        if left < 60:
            print('time box: %d rows left; rerun to resume' % (len(todo) - todo.index(r)))
            return 2
        target = '%s:%s' % (r['unit'], r['addr'])
        jf = os.path.join(a.out, r['addr'] + '.json')
        per = min(a.per_row, max(30, left - 150))
        cmd = [sys.executable, os.path.join(HERE, 'knot.py'), 'shift', target, '--json', jf, '--grid', str(a.grid),
               '--max-events', str(a.max_events), '--jobs', str(a.jobs), '--max-seconds', '%d' % per, '--no-precheck']
        t1 = time.time()
        err = None
        try:
            p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding='latin-1', timeout=per + 400)
            open(os.path.join(a.out, r['addr'] + '.log'), 'w', encoding='latin-1').write(p.stdout + '\n--- stderr\n' + p.stderr[-4000:])
            if not os.path.exists(jf):
                err = 'no result (rc %s): %s' % (p.returncode, (p.stderr or p.stdout)[-200:].replace('\n', ' '))
        except subprocess.TimeoutExpired:
            err = 'timeout'
        if err:
            json.dump(dict(target=target, base=r['score'], cur=r['score'], events=[], error=err), open(jf, 'w'))
            print('%s %s: FAILED %s (%.0f s)' % (r['addr'], r['unit'], err[:120], time.time() - t1), flush=True)
            continue
        j = json.load(open(jf))
        print('%s %-20s scratch %3d  %.2f -> %.2f  %s (%.0f s)' % (
            r['addr'], r['unit'], r['scratch'], j['base'], j['cur'],
            '; '.join('cursor %d %d %s' % (e['k'], e['value'], 'MORE' if e['step'] == 1 else 'FEWER') for e in j['events']) or 'no gain',
            time.time() - t1), flush=True)
    print('sweep done')
    return 0


if __name__ == '__main__':
    sys.exit(main() or 0)
