#!/usr/bin/env python
"""Post-ship hook: everything the coordinator did by hand after a verified ship, except the upload.

  python tools/postship.py <sha> [--pushed]        (run by tools/ship.py after a successful ship; safe to re-run)

1. regenerates every dashboard dataset in notes/progress with LR2_SHARED set: progress_data.py (summary, regions,
   ...), progress_history.py (history, verification), progress_forecast.py (forecast.json: projected finish
   dates), progress_plan.py (roadmap, similarity), progress_treemap.py
   (treemap), progress_extra.py (exe_score, causes, checks, names, endgame, wholeexe, quality, wholeexe_history); the scripts read the newest notes/equiv_full<N>.json
2. --pushed: rewrites the "- origin/main = ..." line under "## Verified state" in notes/HANDOFF.md (sha, date, exact
   and tested-equivalent counts, runtime %, the equiv file used); the previous text moves behind "[older:]"
   (the oldest segments are trimmed so the line stays readable)
3. writes notes/progress/DASHBOARD_STALE (sha, time, pushed, the regenerated files and their datasets): the
   coordinator uploads those files (upload_asset + db_write source.url) and deletes the file.
Every step is independent: a failing script is reported and the rest still runs; the exit code is 1 when anything
failed (ship.py prints it and still reports the ship OK).
"""
import glob
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', ROOT)
NOTES = os.path.join(SHARED, 'notes')
OUT = os.path.join(NOTES, 'progress')
HANDOFF = os.path.join(NOTES, 'HANDOFF.md')
STALE = os.path.join(OUT, 'DASHBOARD_STALE')
SCRIPTS = ['progress_data.py', 'progress_history.py', 'progress_forecast.py', 'progress_plan.py', 'progress_treemap.py', 'progress_extra.py', 'fnindex.py', 'census.py']
KEEP_OLDER = 6      # [older:] segments kept on the HANDOFF verified line


def load(name, default=None):
    try:
        return json.load(open(os.path.join(OUT, name)))
    except Exception:
        return default


def numbers():
    """-> dict exact, exact_pct, equiv, runtime_pct, equiv_file (None where unknown)"""
    ver = {r.get('order'): r for r in (load('verification.json') or [])}
    n = {'exact': ver.get(1, {}).get('functions'), 'exact_pct': ver.get(1, {}).get('share_pct'),
         'equiv': ver.get(2, {}).get('functions'), 'runtime_pct': None, 'equiv_file': None}
    summ = load('summary.json')
    if n['exact'] is None and summ:
        n['exact'] = summ[0].get('functions_matched')
    for r in load('roadmap.json') or []:
        if 'original game' in str(r.get('phase', '')).lower() and r.get('progress') is not None:
            n['runtime_pct'] = r['progress']
    ef = []
    for p in glob.glob(os.path.join(NOTES, 'equiv_full*.json')):
        m = re.match(r'equiv_full(\d+)\.json$', os.path.basename(p))
        if m:
            ef.append((int(m.group(1)), os.path.basename(p)))
    n['equiv_file'] = max(ef)[1] if ef else None
    return n


def handoff_line(sha, n, when):
    fmt = lambda v, suf='': '?' if v is None else '%s%s' % (v, suf)
    return ('- origin/main = %s (%s game fns at 100%% = %s; %s tested equivalent (%s); runtime %s; auto-shipped %s by '
            'tools/ship.py + postship.py)' % (sha[:7], fmt(n['exact']), fmt(n['exact_pct'], '%'), fmt(n['equiv']),
                                             n['equiv_file'] or 'no equiv file', fmt(n['runtime_pct'], '%'), when))


def update_handoff(sha, n, when):
    text = open(HANDOFF, encoding='utf-8', newline='').read()
    lines = text.split('\n')
    try:
        sec = next(i for i, l in enumerate(lines) if l.strip().lower().startswith('## verified state'))
    except StopIteration:
        return 'HANDOFF.md: no "## Verified state" section; not updated'
    for i in range(sec + 1, len(lines)):
        if lines[i].startswith('## '):
            break
        if lines[i].startswith('- origin/main = '):
            cr = '\r' if lines[i].endswith('\r') else ''
            old = lines[i].rstrip('\r')[len('- origin/main = '):]
            if old.startswith(sha[:7] + ' '):
                old = old.split(' [older:] ', 1)[1] if ' [older:] ' in old else ''
            segs = [x for x in old.split(' [older:] ') if x.strip()]
            trimmed = len(segs) > KEEP_OLDER
            older = ' [older:] '.join(segs[:KEEP_OLDER]) + (' [older segments trimmed; see notes/progress/ships.json]' if trimmed else '')
            lines[i] = handoff_line(sha, n, when) + ((' [older:] ' + older) if older else '') + cr
            tmp = HANDOFF + '.tmp%d' % os.getpid()
            open(tmp, 'w', encoding='utf-8', newline='').write('\n'.join(lines))
            os.replace(tmp, HANDOFF)
            return 'HANDOFF.md verified line -> %s' % sha[:7]
    return 'HANDOFF.md: no "- origin/main = " line in the Verified state section; not updated'


def main():
    a = sys.argv[1:]
    pushed = '--pushed' in a
    refs = [x for x in a if not x.startswith('--')]
    if len(refs) != 1:
        print(__doc__)
        return 2
    sha = refs[0]
    t0 = time.time()
    failed = []
    before = {p: os.path.getmtime(p) for p in glob.glob(os.path.join(OUT, '*.json'))}
    env = dict(os.environ, LR2_SHARED=SHARED)
    for s in SCRIPTS:
        path = os.path.join(ROOT, 'tools', s)
        if not os.path.exists(path):
            failed.append('%s missing' % s)
            continue
        try:
            r = subprocess.run([sys.executable, path], capture_output=True, text=True, errors='replace', env=env, timeout=900)
            if r.returncode:
                failed.append('%s exit %d: %s' % (s, r.returncode, ' '.join((r.stdout + r.stderr).split())[-200:]))
        except Exception as ex:
            failed.append('%s: %r' % (s, ex))
    changed = sorted(os.path.basename(p) for p in glob.glob(os.path.join(OUT, '*.json'))
                     if p not in before or os.path.getmtime(p) != before[p])
    changed = [c for c in changed if c != 'ships.json']
    n = numbers()
    when = time.strftime('%Y-%m-%d %H:%M')
    msg = []
    if pushed:
        try:
            msg.append(update_handoff(sha, n, when))
        except Exception as ex:
            failed.append('HANDOFF update: %r' % (ex,))
    try:
        with open(STALE + '.tmp', 'w', encoding='utf-8') as f:
            f.write('sha %s\ntime %s\npushed %s\n' % (sha[:7], time.strftime('%Y-%m-%dT%H:%M:%S%z'), 'yes' if pushed else 'no'))
            f.write('exact %s (%s%%), tested equivalent %s (%s), runtime %s%%\n' % (
                n['exact'], n['exact_pct'], n['equiv'], n['equiv_file'], n['runtime_pct']))
            f.write('regenerated (upload each as an asset, then db_write datasets/<name> source.url):\n')
            for c in changed:
                f.write('  notes/progress/%s -> datasets/%s\n' % (c, c[:-5]))
            if failed:
                f.write('hook problems (these files may be stale):\n' + ''.join('  %s\n' % x for x in failed))
            f.write('delete this file after the upload\n')
        os.replace(STALE + '.tmp', STALE)
        msg.append('DASHBOARD_STALE written (%d files: %s)' % (len(changed), ', '.join(changed)))
    except Exception as ex:
        failed.append('DASHBOARD_STALE: %r' % (ex,))
    for m in msg:
        print('post-ship: ' + m)
    for f in failed:
        print('post-ship PROBLEM: ' + f)
    print('post-ship hook %s in %d s' % ('done' if not failed else 'finished with %d problem(s)' % len(failed), time.time() - t0))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
