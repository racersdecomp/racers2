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

# sample function: a synthetic address. A real one can enter tools/tie_rows.tsv (0x4297d0 did), whose drops are excused.
SYN = 0x7f000010


def fn(addr, matching, effective=False):
	e = {'address': '0x%x' % addr, 'name': 'f%x' % addr, 'matching': matching, 'recomp': '0x1000', 'type': 1}
	if effective:
		e['effective'] = True
	return e


def run(before, after, integ=None):
	d = precheck.SHARED
	os.makedirs(os.path.join(d, 'notes', 'reccmp_cache'), exist_ok=True)
	sha = 'a' * 40
	json.dump({'data': before}, open(os.path.join(d, 'notes', 'reccmp_cache', sha + '.json'), 'w'))
	ip = os.path.join(d, 'notes', 'reccmp_cache', precheck.git('rev-parse', 'integration^{commit}') + '.json')
	if integ is not None:   # cached JSON of the CURRENT integration head (tools21: carried rows are not new drops)
		json.dump({'data': integ}, open(ip, 'w'))
	elif os.path.exists(ip):
		os.remove(ip)
	cur = os.path.join(d, 'cur.json')
	json.dump({'data': after}, open(cur, 'w'))
	precheck.results.clear()
	buf = io.StringIO()
	with redirect_stdout(buf):
		precheck.check_e(sha, cur)
	return precheck.results[-1], buf.getvalue()


CASES = [
	# name, before, after, expected status, text expected in output
	('exact -> effective (matching 0.9985, effective)', [fn(SYN, 1.0)], [fn(SYN, 0.9985, True)], 'FAIL', 'effective match only'),
	('exact -> effective (matching still 1.0, flagged)', [fn(SYN, 1.0)], [fn(SYN, 1.0, True)], 'FAIL', 'effective match only'),
	('exact -> 95%', [fn(SYN, 1.0)], [fn(SYN, 0.95)], 'FAIL', '95.00%'),
	('exact -> removed', [fn(SYN, 1.0)], [], 'FAIL', 'not compared'),
	('exact -> exact', [fn(SYN, 1.0)], [fn(SYN, 1.0)], 'PASS', ''),
	# fix1: effective 100 (matching 1.0 flagged effective) is a score to keep (0x4edc50 fell to 94.44% unnoticed)
	('effective 100 -> 94.44%', [fn(0x4edc50, 1.0, True)], [fn(0x4edc50, 0.9444)], 'FAIL', '94.44%'),
	('effective 100 -> removed', [fn(0x4edc50, 1.0, True)], [], 'FAIL', 'not compared'),
	('effective 100 -> effective 100', [fn(0x4edc50, 1.0, True)], [fn(0x4edc50, 1.0, True)], 'PASS', ''),
	('effective (raw 98.86) -> raw 99.43 not effective', [fn(0x422710, 0.9886, True)], [fn(0x422710, 0.9943)], 'FAIL', '99.43%'),
	('effective (raw 98.86) -> effective (raw 99.10)', [fn(0x422710, 0.9886, True)], [fn(0x422710, 0.9910, True)], 'PASS', ''),
	('effective 100 -> exact 100', [fn(0x4edc50, 1.0, True)], [fn(0x4edc50, 1.0)], 'PASS', ''),
	('effective <100 -> lower (never 100)', [fn(SYN, 0.99, True)], [fn(SYN, 0.9, True)], 'PASS', ''),
	('effective -> exact', [fn(SYN, 0.99, True)], [fn(SYN, 1.0)], 'PASS', ''),
	('partial -> partial', [fn(SYN, 0.5)], [fn(SYN, 0.6)], 'PASS', ''),
]


def vt(addr, matching):
	return {'address': '0x%x' % addr, 'name': 'vt%x' % addr, 'matching': matching, 'recomp': '0x1000', 'type': 5}


# name, before, after, integration, status
INTEG_CASES = [
	('already 95% on integration: not a new drop', [fn(SYN, 1.0)], [fn(SYN, 0.9)], [fn(SYN, 0.95)], 'PASS'),
	('vtable already below on integration: not a new drop', [vt(0x530200, 1.0)], [vt(0x530200, 0.5)], [vt(0x530200, 0.5)], 'PASS'),
	('still 100% on integration: a real drop', [fn(SYN, 1.0)], [fn(SYN, 0.9)], [fn(SYN, 1.0)], 'FAIL'),
	('effective 100 on integration: a real drop', [fn(0x4edc50, 1.0, True)], [fn(0x4edc50, 0.9444)], [fn(0x4edc50, 1.0, True)], 'FAIL'),
	('vtable 100% on integration: a real drop', [vt(0x530200, 1.0)], [vt(0x530200, 0.5)], [vt(0x530200, 1.0)], 'FAIL'),
]


def main():
	bad = 0
	for name, before, after, integ, want in INTEG_CASES:
		got, out = run(before, after, integ)
		ok = got == want
		bad += not ok
		print('%s  %s -> %s' % ('ok  ' if ok else 'BAD ', name, got))
	for name, before, after, want, text in CASES:
		got, out = run(before, after)
		ok = got == want and text in out
		bad += not ok
		print('%s  %s -> %s%s' % ('ok  ' if ok else 'BAD ', name, got, '' if ok else '   (wanted %s %r)\n%s' % (want, text, out)))
	print('%d case(s) failed' % bad if bad else 'all %d cases passed' % (len(CASES) + len(INTEG_CASES)))
	return 1 if bad else 0


if __name__ == '__main__':
	sys.exit(main())
