#!/usr/bin/env python
"""idiomscan.py - signature detector for repeatable source idioms (pat1, 2026-11-29).

For every non-exact function in build/reccmp.json, disassemble the ORIGINAL and OUR code and count short
instruction signatures that this round's closures turned on. A row is a HIT when the original has more of a
signature than ours (or ours has an anti-signature the original lacks).

  idiomscan.py [--sig NAME,...] [--min 1] [--out FILE]      rank all non-exact rows
  idiomscan.py 0xADDR                                       per-signature counts for one row, with orig sites

Signatures (orig count > ours = hit):
  FPA1   `fld st(0)` then fmul/fadd/fsub/fdiv with a MEMORY operand: a scalar resident on the x87 stack, assigned
         inside its first use (`a.x *= (s = expr); a.y *= s;`), b347 0x4fbab0 / 0x45ec40, rule FP-A1.
  XR2    `fld st(0)` then fcom/fcomp: a value assigned inside its test `if ((x = expr) >= k)`, b350 0x4c6fe0.
  DUP    any `fld st(0)` (superset of the two above).
  FSTP2  ours stores then reloads the same slot (`fstp [m]` ... `fld [m]` next) where the original keeps it resident:
         ours count > orig (anti-signature).
  LEACMP ours `lea r,[x-k]; cmp r,imm` loop exit the original lacks: flat index where the original has a 2D row
         index / biased IV (b351 0x424430) - anti-signature.
  FSTMRG orig has fewer `fstp` than ours with equal fld count (b352 0x48a2f0 tail-merged stores) - weak.
Rank: sum of hit deltas * unmatched bytes estimate (size * (1 - score)).
"""
import argparse, bisect, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import similar as S

ROOT = os.path.dirname(HERE)
BUILD = os.path.join(ROOT, 'build')
OURS = os.path.join(BUILD, 'LEGORacers2.exe')
RJSON = os.path.join(BUILD, 'reccmp.json')

ARITH = re.compile(r'^f(mul|add|sub|subr|div|divr)$')


def dis(img, a, n):
	code = img.read(a, n)
	out = []
	for ins in S.cs().disasm(code, a):
		out.append((ins.address, ins.mnemonic, ins.op_str))
		if ins.mnemonic == 'ret' and ins.address + ins.size >= a + n - 16:
			pass
	return out


def counts(ins):
	c = {'FPA1': [], 'XR2': [], 'DUP': [], 'FSTP2': [], 'LEACMP': [], 'FSTP': 0, 'FLD': 0}
	for i, (va, m, op) in enumerate(ins):
		nxt = ins[i + 1] if i + 1 < len(ins) else (0, '', '')
		if m == 'fld' and op == 'st(0)':
			c['DUP'].append(va)
			if ARITH.match(nxt[1]) and '[' in nxt[2]:
				c['FPA1'].append(va)
			if nxt[1] in ('fcom', 'fcomp'):
				c['XR2'].append(va)
		if m == 'fstp' and '[' in op and nxt[1] == 'fld' and nxt[2] == op:
			c['FSTP2'].append(va)
		if m == 'lea' and re.search(r'\[e\w\w - 0x', op) and nxt[1] == 'cmp':
			r = op.split(',')[0]
			if nxt[2].startswith(r + ','):
				c['LEACMP'].append(va)
		if m == 'fstp':
			c['FSTP'] += 1
		if m.startswith('fld'):
			c['FLD'] += 1
	return c


def load():
	d = json.load(open(RJSON))['data']
	fns = [x for x in d if x.get('type') == 1 and x.get('recomp')]
	starts = sorted(int(x['recomp'], 16) for x in fns)
	orig = {a: sz for a, sz, name, th in S.load_funcs()}
	return fns, starts, orig


def scan_one(x, starts, orig, io, ir):
	a = int(x['address'], 16)
	sz = orig.get(a)
	if not sz:
		return None
	r = int(x['recomp'], 16)
	k = bisect.bisect_right(starts, r)
	rsz = min((starts[k] - r) if k < len(starts) else sz * 2, sz * 3 + 64)
	co = counts(dis(io, a, sz))
	cr = counts(dis(ir, r, rsz))
	hits = {}
	for s in ('FPA1', 'XR2', 'DUP'):
		dlt = len(co[s]) - len(cr[s])
		if dlt > 0:
			hits[s] = dlt
	for s in ('FSTP2', 'LEACMP'):
		dlt = len(cr[s]) - len(co[s])
		if dlt > 0:
			hits[s] = dlt
	if co['FLD'] == cr['FLD'] and cr['FSTP'] > co['FSTP']:
		hits['FSTMRG'] = cr['FSTP'] - co['FSTP']
	return a, sz, x['matching'], hits, co, cr


def claimed():
	"""addresses in RUNNING workers' FN lines (notes newer than 8 h) and il_targets.md"""
	import time
	notes = os.path.join(S.SHARED, 'notes')
	out = set()
	now = time.time()
	wdir = os.path.join(notes, 'workers')
	for f in os.listdir(wdir):
		p = os.path.join(wdir, f)
		if f.startswith('pat1') or now - os.stat(p).st_mtime > 8 * 3600:
			continue
		for line in open(p, encoding='utf-8', errors='replace'):
			if line.startswith('FN '):
				m = re.match(r'FN (0x[0-9a-f]+)', line)
				if m:
					out.add(int(m.group(1), 16))
	try:
		for line in open(os.path.join(notes, 'il_targets.md'), encoding='utf-8', errors='replace'):
			for m in re.findall(r'0x4[0-9a-f]{5}', line):
				out.add(int(m, 16))
	except OSError:
		pass
	return out


def main():
	ap = argparse.ArgumentParser()
	ap.add_argument('addr', nargs='?')
	ap.add_argument('--sig', default='')
	ap.add_argument('--out')
	a = ap.parse_args()
	fns, starts, orig = load()
	io, ir = S.Image(S.EXE), S.Image(OURS)
	if a.addr:
		want = int(a.addr, 16)
		x = [f for f in fns if int(f['address'], 16) == want][0]
		res = scan_one(x, starts, orig, io, ir)
		_, sz, m, hits, co, cr = res
		print('0x%x size %d %.2f hits %s' % (want, sz, m * 100, hits))
		for s in ('FPA1', 'XR2', 'DUP', 'FSTP2', 'LEACMP'):
			print('  %-6s orig %s  ours %s' % (s, ' '.join('%x' % v for v in co[s]), ' '.join('%x' % v for v in cr[s])))
		return
	sigs = set(a.sig.split(',')) if a.sig else None
	cl = claimed()
	rows = []
	for x in fns:
		if x.get('library') or x.get('stub') or x['matching'] >= 0.99999:
			continue
		res = scan_one(x, starts, orig, io, ir)
		if not res:
			continue
		ad, sz, m, hits, co, cr = res
		if sigs:
			hits = {k: v for k, v in hits.items() if k in sigs}
		if not hits:
			continue
		w = sum(v for k, v in hits.items() if k != 'DUP') or 0.5
		rows.append((w * sz * (1 - m), ad, sz, m, hits, ad in cl))
	rows.sort(reverse=True)
	fh = open(a.out, 'w') if a.out else sys.stdout
	for sc, ad, sz, m, hits, c in rows:
		print('0x%x %5d %6.2f %-40s %s' % (ad, sz, m * 100, ' '.join('%s+%d' % kv for kv in sorted(hits.items())),
		                                    'CLAIMED' if c else ''), file=fh)
	print('%d rows' % len(rows), file=sys.stderr)


if __name__ == '__main__':
	main()
