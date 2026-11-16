#!/usr/bin/env python
"""tieflip.py 0xADDR [--max 64] [--unit FILE.cpp] [--quiet]

VC6 breaks exact ties between equally weighted register candidates with a file-wide symbol counter (mod 64), so
declaring anything earlier in a translation unit - also via a header - can flip registers in later functions that were
not touched (notes/workers/reg3.md). For a function whose only difference from the original is a swap between registers
holding equally weighted values, this searches k = 0..max-1 padding declarations `extern int lr2_tie_pad_N;`
inserted before the function's first line (annotation comment) in a scratch copy of its FULL unit, and prints a table:

    k   target score   other functions changed   dropped from 100%

The target is compiled inside its full unit (tools/sx.py harness = the permuter's exact scratch compile + scorer,
needs a full build in build/). Nothing is applied to src/: the best candidate is printed as a proposed edit. Padding
is acceptable in the tree only where it brings the function to 100% without dropping another function.
Only functions AFTER the insertion point can change (earlier ones keep their symbol numbers).
tools/regwhy.py is run first (informational: shows whether the register difference is a tie between equally weighted
webs; if it cannot tell the search is run anyway).
"""
import argparse
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import sx  # noqa: E402

TAG = '// match-only: tie-break padding (file-wide symbol counter, see docs/internal)'


def find_unit(addr):
	pat = re.compile(r'// FUNCTION: LEGORACERS2 0x0*%x\b' % addr, re.I)
	for f in sorted(os.listdir(os.path.join(ROOT, 'src'))):
		if f.endswith('.cpp') and f != 'stubs_auto.cpp':
			if pat.search(open(os.path.join(ROOT, 'src', f), errors='replace').read()):
				return f
	sys.exit('no FUNCTION annotation for 0x%x in src/*.cpp' % addr)


def pad_text(text, addr, k):
	lines = text.split('\n')
	pat = re.compile(r'// FUNCTION: LEGORACERS2 0x0*%x\b' % addr, re.I)
	for i, l in enumerate(lines):
		if pat.search(l):
			pad = ['extern int lr2_tie_pad_%d;' % n for n in range(k)]
			return '\n'.join(lines[:i] + pad + lines[i:]), i
	raise KeyError(addr)


def main():
	ap = argparse.ArgumentParser()
	ap.add_argument('addr')
	ap.add_argument('--max', type=int, default=64)
	ap.add_argument('--unit')
	ap.add_argument('--jobs', type=int, default=3)
	ap.add_argument('--no-regwhy', action='store_true')
	ap.add_argument('--show', type=int, metavar='K', help='print the remaining diff of the target at k=K and exit')
	a = ap.parse_args()
	addr = int(a.addr, 16)
	unit = a.unit or find_unit(addr)
	if not a.no_regwhy:
		try:
			r = subprocess.run([sys.executable, os.path.join(HERE, 'regwhy.py'), '0x%x' % addr], capture_output=True, text=True,
			                   timeout=120, cwd=ROOT)
			print('regwhy 0x%x (informational):' % addr)
			print('\n'.join('  ' + x for x in (r.stdout + r.stderr).strip().splitlines()[:25]))
		except Exception as e:  # pylint: disable=broad-except
			print('regwhy failed (%s); trying anyway' % e)
	h = sx.Harness(ROOT, work=os.path.join(ROOT, 'build', 'scratch-tieflip'))
	src = h.src(unit)
	text = open(src, errors='replace', newline='').read().replace('\r\n', '\n')
	funcs = h.funcs(src, text)
	FLAGS = dict(remove=['/Ox', '/Gf'], add=['/O2'])   # /O2 = COMDAT per function: the scorer needs it (same codegen as the build's /Ox /Gf)
	base_obj = h.compile(src, text=text, tag='base', **FLAGS)
	if not base_obj:
		sys.exit('unit does not compile: ' + h.last_log[-400:])
	base = h.score_unit(src, base_obj)
	if addr not in base:
		sys.exit('0x%x not scored in %s' % (addr, unit))
	print('unit %s: %d functions scored; 0x%x base %.4f' % (unit, len(base), addr, base[addr][0]))
	_, line0 = pad_text(text, addr, 0)
	if a.show is not None:
		t, _ = pad_text(text, addr, a.show)
		o = h.compile(src, text=t, tag='show', **FLAGS)
		print(h.diff(addr, src, o))
		return

	def run(k):
		t, _ = pad_text(text, addr, k)
		o = h.compile(src, text=t, tag='k%d' % k, **FLAGS)
		if not o:
			return k, None
		return k, h.score_unit(src, o)

	rows = {}
	with ThreadPoolExecutor(a.jobs) as ex:
		for k, sc in ex.map(run, range(a.max)):
			rows[k] = sc
	print('\n%3s  %-9s %-14s %s' % ('k', 'target', 'others changed', 'dropped from 100% / lowered'))
	best = None
	for k in range(a.max):
		sc = rows[k]
		if sc is None:
			print('%3d  compile failed' % k)
			continue
		t = sc.get(addr, (-1, False))[0]
		ch = [x for x in sc if x != addr and x in base and abs(sc[x][0] - base[x][0]) > 1e-9]
		drop = ['%x %.1f>%.1f' % (x, base[x][0] * 100, sc[x][0] * 100) for x in ch if sc[x][0] < base[x][0]]
		mark = ''
		if t >= 1.0 - 1e-9 and addr in base:
			mark = ' PERFECT'
			if not any(base[x][0] >= 1.0 and sc[x][0] < 1.0 for x in ch) and not drop and best is None:
				best = k
				mark += ' CLEAN <== proposed'
		print('%3d  %7.3f%%  %-14d %s%s' % (k, t * 100, len(ch), ', '.join(drop[:6]) + (' ...' if len(drop) > 6 else ''), mark))
	perfect = [k for k in range(a.max) if rows[k] and rows[k].get(addr, (0,))[0] >= 1.0 - 1e-9]
	print('\nk values making 0x%x byte-identical: %s' % (addr, perfect or 'none'))
	if best is not None:
		print('\nProposed edit in src/%s, immediately above the `// FUNCTION: LEGORACERS2 0x%x` line (line %d):' % (unit, addr, line0 + 1))
		print(TAG)
		for n in range(best):
			print('extern int lr2_tie_pad_%d;' % n)
		if best == 0:
			print('(k = 0: already identical)')
	else:
		print('\nNo clean k (100%% without dropping another function) in 0..%d: nothing to apply.' % (a.max - 1))


if __name__ == '__main__':
	main()
