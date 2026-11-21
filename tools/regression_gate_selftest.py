#!/usr/bin/env python
"""Self-test for precheck check e (the land.py regression gate): exact 100% -> effective ("100%*") or lower must FAIL.

  python tools/regression_gate_selftest.py

Builds a synthetic before/after pair of reccmp JSON files in a temp dir and runs precheck.check_e on them.
Exit 0 = every case behaved as expected.
"""
import io
import json
import os
import sys
import tempfile
from contextlib import redirect_stdout

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
os.environ['LR2_SHARED'] = tempfile.mkdtemp(prefix='gate_selftest_')
import precheck   # noqa: E402


def fn(addr, matching, effective=False):
	e = {'address': '0x%x' % addr, 'name': 'f%x' % addr, 'matching': matching, 'recomp': '0x1000', 'type': 1}
	if effective:
		e['effective'] = True
	return e


def run(before, after):
	d = precheck.SHARED
	os.makedirs(os.path.join(d, 'notes', 'reccmp_cache'), exist_ok=True)
	sha = 'a' * 40
	json.dump({'data': before}, open(os.path.join(d, 'notes', 'reccmp_cache', sha + '.json'), 'w'))
	cur = os.path.join(d, 'cur.json')
	json.dump({'data': after}, open(cur, 'w'))
	precheck.results.clear()
	buf = io.StringIO()
	with redirect_stdout(buf):
		precheck.check_e(sha, cur)
	return precheck.results[-1], buf.getvalue()


CASES = [
	# name, before, after, expected status, text expected in output
	('exact -> effective (matching 0.9985, effective)', [fn(0x4297d0, 1.0)], [fn(0x4297d0, 0.9985, True)], 'FAIL', '99.85%'),
	('exact -> effective (matching still 1.0, flagged)', [fn(0x4297d0, 1.0)], [fn(0x4297d0, 1.0, True)], 'FAIL', 'effective match only'),
	('exact -> 95%', [fn(0x4297d0, 1.0)], [fn(0x4297d0, 0.95)], 'FAIL', '95.00%'),
	('exact -> removed', [fn(0x4297d0, 1.0)], [], 'FAIL', 'not compared'),
	('exact -> exact', [fn(0x4297d0, 1.0)], [fn(0x4297d0, 1.0)], 'PASS', ''),
	('effective -> lower (not exact before)', [fn(0x4297d0, 0.99, True)], [fn(0x4297d0, 0.9, True)], 'PASS', ''),
	('effective -> exact', [fn(0x4297d0, 0.99, True)], [fn(0x4297d0, 1.0)], 'PASS', ''),
	('partial -> partial', [fn(0x4297d0, 0.5)], [fn(0x4297d0, 0.6)], 'PASS', ''),
]


def main():
	bad = 0
	for name, before, after, want, text in CASES:
		got, out = run(before, after)
		ok = got == want and text in out
		bad += not ok
		print('%s  %s -> %s%s' % ('ok  ' if ok else 'BAD ', name, got, '' if ok else '   (wanted %s %r)\n%s' % (want, text, out)))
	print('%d case(s) failed' % bad if bad else 'all %d cases passed' % len(CASES))
	return 1 if bad else 0


if __name__ == '__main__':
	sys.exit(main())
