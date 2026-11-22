#!/usr/bin/env python
"""lit2_probe.py TEMPLATE.cpp --sub NAME=v1,v2,... [--sub ...] [--dirlen N,N,...] [--flags "/Ox /Gf"] [--show FN]

Small codegen probe for prior-art claims (notes/prior_art_3.md). The template holds markers that are filled
from the --sub values:
    @NAME@          replaced by the value
    @PAD:NAME@      replaced by N lines `extern int lit2_pad_<i>;` where N is the value
Every combination is compiled once with our cl (/c /FAs, project flags by default) in its own scratch
directory under build/scratch-lit2/probe/. Then for each function in the listing the variants are grouped by
identical code (comments, source lines and labels removed). --dirlen N pads the scratch directory name so the
source path is N characters longer (the path-length claim). --show FN prints FN's code for each group.
Needs tools/env.sh sourced (cl on PATH, INCLUDE set).
"""
import argparse
import hashlib
import itertools
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
OUT = os.path.join(ROOT, 'build', 'scratch-lit2', 'probe')


def fill(text, combo):
	for name, val in combo:
		if '@PAD:%s@' % name in text:
			text = text.replace('@PAD:%s@' % name, ''.join('extern int lit2_pad_%s_%d;\n' % (name, i) for i in range(int(val))))
		text = text.replace('@%s@' % name, val)
	return text


def functions(asm):
	out, cur, body, frame = {}, None, [], {}
	for line in asm.splitlines():
		d = re.match(r'^(_\w+\$\d*) = (-?\d+)', line)
		if d and not cur:
			frame[d.group(1)] = d.group(2)  # symbolic frame offsets: compare numbers, not names
			continue
		m = re.match(r'^(\S+)\s+PROC NEAR', line)
		if m:
			cur, body = m.group(1), []
			continue
		if cur and re.match(r'^%s\s+ENDP' % re.escape(cur), line):
			out[cur] = '\n'.join(body)
			cur, frame = None, {}
			continue
		if cur:
			s = line.split(';')[0].rstrip()
			if not s.strip() or re.match(r'^\$L\d+:', s.strip()) or s.strip().startswith('npad'):
				continue
			for k in sorted(frame, key=len, reverse=True):
				s = s.replace(k + '[', '(%s)[' % frame[k])
			s = re.sub(r'\$L\d+', 'L', s)
			s = re.sub(r'\$(SG|S|E|T)\d+', r'$\1n', s)  # counter-numbered names, not code
			s = re.sub(r'(_\w+|\$\w+)\$\d+', r'\1$n', s)  # block-scope locals and goto labels carry the symbol number
			body.append(s.strip())
	return out


def build(job):
	idx, combo, text, dirlen, flags = job
	tag = '_'.join('%s%s' % (n, v) for n, v in combo) or 'base'
	d = os.path.join(OUT, ('x' * dirlen) + 'v%d' % idx)
	if os.path.isdir(d):
		shutil.rmtree(d)
	os.makedirs(d)
	src = os.path.join(d, 'p.cpp')
	with open(src, 'w') as f:
		f.write(text)
	env = dict(os.environ, TMP=d, TEMP=d)
	r = subprocess.run(['cl', '/nologo', '/c', '/W3'] + flags.split() + ['/FAs', 'p.cpp'], cwd=d, env=env,
		capture_output=True, text=True)
	asm = os.path.join(d, 'p.asm')
	if r.returncode or not os.path.exists(asm):
		return tag, dirlen, None, r.stdout + r.stderr
	return tag, dirlen, functions(open(asm, errors='replace').read()), ''


def main():
	ap = argparse.ArgumentParser()
	ap.add_argument('template')
	ap.add_argument('--sub', action='append', default=[])
	ap.add_argument('--dirlen', default='0')
	ap.add_argument('--flags', default='/Ox /Gf')
	ap.add_argument('--show', action='append', default=[])
	ap.add_argument('-j', type=int, default=6)
	a = ap.parse_args()
	tmpl = open(a.template).read()
	axes = []
	for s in a.sub:
		n, vals = s.split('=', 1)
		axes.append([(n, v) for v in vals.split(',')])
	combos = list(itertools.product(*axes)) if axes else [()]
	jobs = []
	for dl in [int(x) for x in a.dirlen.split(',')]:
		for c in combos:
			jobs.append((len(jobs), c, fill(tmpl, c), dl, a.flags))
	with ThreadPoolExecutor(a.j) as ex:
		res = list(ex.map(build, jobs))
	fns = {}
	for tag, dl, funcs, err in res:
		label = tag + ('' if len(set(j[3] for j in jobs)) == 1 else '/d%d' % dl)
		if funcs is None:
			print('COMPILE FAILED', label, err[:400])
			continue
		for fn, code in funcs.items():
			fns.setdefault(fn, {}).setdefault(hashlib.md5(code.encode()).hexdigest()[:6], []).append((label, code))
	for fn in sorted(fns):
		groups = fns[fn]
		print('%s: %d distinct' % (fn, len(groups)))
		for h, items in groups.items():
			print('   %s: %s' % (h, ' '.join(l for l, _ in items)))
			if any(s in fn for s in a.show):
				print('      ' + items[0][1].replace('\n', '\n      '))


if __name__ == '__main__':
	main()
