"""g10watch.py (gtr1, 2026-12-09) - state of the G10 / S watch list (tools/g10watch.txt) between two reccmp JSONs.

The same handful of functions flip between 100 / 100* / ~99 on nearly every header-changing land (rule G10: a
declaration edit moves the symbol numbers of their freed address constants mod 64; S rows: the $S counter). land.py
prints this table after its precheck so the coordinator sees their state per land, also when the drop is listed.

  python tools/g10watch.py                       build/precheck_cur.json (or build/reccmp.json) vs integration's cache
  python tools/g10watch.py BASE.json CUR.json
"""
import re, json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIST = os.path.join(ROOT, 'tools', 'g10watch.txt')


def watchlist(path=LIST):
    rows = []
    try:
        for ln in open(path):
            p = re.split(r'\t| {2,}', ln.strip(), maxsplit=2)
            if p and not p[0].startswith('#'):
                rows.append((p[0].lower(), p[1] if len(p) > 1 else '', p[2].strip() if len(p) > 2 else ''))
    except OSError:
        pass
    return rows


def scores(path):
    """address -> '100', '100*' or '99.85' (None if the JSON is missing)"""
    if not path or not os.path.exists(path):
        return None
    out = {}
    for e in json.load(open(path))['data']:
        m = e.get('matching')
        if m is None:
            continue
        out[e['address'].lower()] = ('100' if m >= 1.0 else '100*' if e.get('effective') else '%.2f' % (m * 100))
    return out


def table(base, cur, rows=None):
    """-> (short one-liner, [lines]); base may be None (then only the current state)"""
    rows = watchlist() if rows is None else rows
    if not rows or cur is None:
        return '', []
    lines, at, moved = [], 0, []
    for a, unit, note in rows:
        n = cur.get(a, '-')
        o = base.get(a, '-') if base else None
        at += n == '100'
        mark = '' if o is None or o == n else ('  FLIP' if '100' in (o, n) else '  moved')
        if mark:
            moved.append('%s %s->%s' % (a, o, n))
        lines.append('  %-9s %-17s %7s -> %-7s%s  %s' % (a, unit, o if o is not None else '?', n, mark, note))
    short = 'G10 watch %d/%d at 100' % (at, len(rows)) + (' (%s)' % ', '.join(moved) if moved else '')
    return short, lines


def report(wt, orig_sha, shared):
    """land.py hook: base = the reccmp cache of the integration commit before the land, cur = this build"""
    cur = os.path.join(wt, 'build', 'precheck_cur.json')
    if not os.path.exists(cur):
        cur = os.path.join(wt, 'build', 'reccmp.json')
    base = os.path.join(shared, 'notes', 'reccmp_cache', orig_sha + '.json')
    return table(scores(base), scores(cur), watchlist(os.path.join(wt, 'tools', 'g10watch.txt')))


def main():
    a = sys.argv[1:]
    if len(a) >= 2:
        base, cur = a[0], a[1]
    else:
        shared = os.environ.get('LR2_SHARED', os.path.join(os.path.dirname(ROOT), 'lr2'))
        sha = subprocess.run(['git', 'rev-parse', 'integration^{commit}'], cwd=ROOT, capture_output=True,
                             text=True).stdout.strip()
        base = os.path.join(shared, 'notes', 'reccmp_cache', sha + '.json')
        cur = a[0] if a else os.path.join(ROOT, 'build', 'precheck_cur.json')
        if not os.path.exists(cur):
            cur = os.path.join(ROOT, 'build', 'reccmp.json')
    short, lines = table(scores(base), scores(cur))
    if not lines:
        print('g10watch: no current JSON (%s)' % cur)
        return 1
    print(short)
    print('\n'.join(lines))
    return 0


if __name__ == '__main__':
    sys.exit(main())
