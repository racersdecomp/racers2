#!/usr/bin/env python
"""Projected finish dates for the dashboard: notes/progress/forecast.json (counts and dates only, public-safe).

  python tools/progress_forecast.py [--duty 0.4] [--now ISO8601]

Inputs: notes/progress/history.json (one row per verified push: time, exact_matches, identical_bytes_pct) and
summary.json / verification.json for the number of game functions. Two targets:
  bytes_100   identical_bytes_pct (share of game-function bytes in byte-identical functions) reaches 100
  funcs_exact exact_matches (byte-identical game functions) reaches the game-function total

Rate: ordinary least squares of the metric against time over the pushes in the last 12 h and the last 24 h
(counted back from the newest push); needs >= 3 pushes and a positive slope, else that window has no projection.
Rates are per wall-clock hour of the window, i.e. what the project achieved while agents were running.

Scenarios (days from as_of = remaining / rate / 24):
  continuous        agents run 24/7 at the fitted rate, straight line.
  continuous_tail   TAIL MODEL: the rate falls linearly with the remaining work, from r (now) to r/k when nothing is
                    left (easy functions run out; k = 2 .. 4 is the band). Then
                    time = remaining / (r * (1 - 1/k)) * ln(k)  = remaining/r * f(k), f(2)=1.386, f(4)=1.848.
  limited           duty cycle d (default 0.4: agents run ~40% of the week because of usage limits): wall time =
                    continuous time / d, straight line.
  limited_tail      the same with the tail model.
Each scenario gives a date range (earliest/latest over the two fit windows and, for tails, over k = 2 and 4).
"""
import datetime
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress_common

OUT = progress_common.OUT
WINDOWS_H = (12, 24)
TAIL_K = (2.0, 4.0)
MIN_POINTS = 3


def parse(t):
    return datetime.datetime.fromisoformat(t.replace('Z', '+00:00'))


def load(name, default=None):
    try:
        return json.load(open(os.path.join(OUT, name)))
    except Exception:
        return default


def slope(pts):
    """OLS slope (units/hour) of [(hours, value)]; None if degenerate."""
    n = len(pts)
    mx = sum(p[0] for p in pts) / n
    my = sum(p[1] for p in pts) / n
    sxx = sum((p[0] - mx) ** 2 for p in pts)
    if sxx <= 0:
        return None
    return sum((p[0] - mx) * (p[1] - my) for p in pts) / sxx


def tail_factor(k):
    import math
    return math.log(k) / (1.0 - 1.0 / k)


def date_of(now, days):
    try:
        return (now + datetime.timedelta(days=days)).strftime('%Y-%m-%d')
    except OverflowError:
        return None


def scenarios(now, remaining, rate_by_window, duty):
    """rate_by_window {h: rate/hour or None} -> {scenario: {days: [lo, hi], dates: [lo, hi]}}"""
    out = {}
    for name, tails, d in (('continuous', (1.0,), 1.0), ('continuous_tail', tuple(tail_factor(k) for k in TAIL_K), 1.0),
                           ('limited', (1.0,), duty), ('limited_tail', tuple(tail_factor(k) for k in TAIL_K), duty)):
        days = [remaining / r / 24.0 / d * f for r in rate_by_window.values() if r and r > 0 for f in tails]
        if not days:
            out[name] = None
            continue
        lo, hi = min(days), max(days)
        out[name] = {'days': [round(lo, 1), round(hi, 1)], 'dates': [date_of(now, lo), date_of(now, hi)]}
    return out


def main():
    a = sys.argv[1:]
    duty = float(a[a.index('--duty') + 1]) if '--duty' in a else 0.4
    hist = [r for r in (load('history.json') or []) if r.get('time')]
    hist.sort(key=lambda r: parse(r['time']))
    if not hist:
        print('no history.json')
        return 1
    last = parse(hist[-1]['time'])
    now = parse(a[a.index('--now') + 1]) if '--now' in a else datetime.datetime.now(last.tzinfo)
    summ = (load('summary.json') or [{}])[0]
    total = summ.get('game_set_functions') or sum(r.get('functions', 0) for r in (load('verification.json') or []))
    cur = hist[-1]
    cur_pct = cur.get('identical_bytes_pct')
    cur_exact = cur.get('exact_matches')

    fits = {}
    for h in WINDOWS_H:
        cut = last - datetime.timedelta(hours=h)
        rows = [r for r in hist if parse(r['time']) >= cut]
        f = {'window_hours': h, 'pushes': len(rows), 'from': rows[0]['time'], 'to': rows[-1]['time'], 'pct_per_hour': None,
             'functions_per_hour': None}
        pp = [((parse(r['time']) - last).total_seconds() / 3600, r['identical_bytes_pct']) for r in rows
              if r.get('identical_bytes_pct') is not None]
        fp = [((parse(r['time']) - last).total_seconds() / 3600, r['exact_matches']) for r in rows
              if r.get('exact_matches') is not None]
        if len(pp) >= MIN_POINTS:
            s = slope(pp)
            f['pct_per_hour'] = round(s, 4) if s and s > 0 else None
        if len(fp) >= MIN_POINTS:
            s = slope(fp)
            f['functions_per_hour'] = round(s, 3) if s and s > 0 else None
        fits[h] = f

    targets = {}
    spec = (('bytes_100', 'Byte-identical = 100%', 'identical bytes %', cur_pct, 100.0, 'pct_per_hour'),
            ('funcs_exact', 'All game functions exact', 'exact functions', cur_exact, total, 'functions_per_hour'))
    for key, label, metric, value, goal, ratekey in spec:
        if value is None or not goal:
            continue
        remaining = goal - value
        rates = {h: fits[h][ratekey] for h in WINDOWS_H}
        targets[key] = {'label': label, 'metric': metric, 'current': value, 'goal': goal, 'remaining': round(remaining, 2),
                        'rate_per_hour': {'%dh' % h: r for h, r in rates.items()},
                        'scenarios': scenarios(now, remaining, rates, duty)}
    doc = {
        'as_of': now.strftime('%Y-%m-%dT%H:%M:%S%z'),
        'latest_push': hist[-1]['time'],
        'latest_commit_count_inputs': {'pushes_in_history': len(hist), 'exact_matches': cur_exact,
                                       'identical_bytes_pct': cur_pct, 'game_functions_total': total},
        'inputs': {'fit': 'least squares over pushes in the last 12 h and the last 24 h before the newest push',
                   'duty_cycle': duty, 'tail_k_band': list(TAIL_K),
                   'tail_time_factors': {'k=%g' % k: round(tail_factor(k), 3) for k in TAIL_K}},
        'model': ('continuous: remaining / rate. continuous_tail: rate falls linearly with remaining work from r to r/k '
                  '(k 2..4), time = remaining/r * ln(k)/(1-1/k). limited: wall time = continuous time / duty cycle '
                  '(agents run that fraction of the week because of usage limits). Date ranges span both fit windows '
                  'and, for tails, k=2 and k=4.'),
        'fit_windows': [fits[h] for h in WINDOWS_H],
        'targets': targets,
    }
    tmp = os.path.join(OUT, 'forecast.json.tmp')
    json.dump(doc, open(tmp, 'w'), indent=1)
    os.replace(tmp, os.path.join(OUT, 'forecast.json'))
    for k, t in targets.items():
        print(k, t['current'], '->', t['goal'], {s: (v and v['dates']) for s, v in t['scenarios'].items()})
    return 0


if __name__ == '__main__':
    sys.exit(main())
