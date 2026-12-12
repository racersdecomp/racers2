#!/usr/bin/env python
"""symsens.py - symbol-count sensitivity (rule G10) of functions, by measurement (cx18).

  python tools/symsens.py 0xADDR [--at fn|inc|top|hdr:NAME.h] [--kind extern] [--range 0-63]
        one function: its unit is compiled with N extra counted declarations at the chosen point, for each N;
        prints the score per N, the best N and the period.
  python tools/symsens.py --unit a.cpp [b.cpp ...] [--at inc,top] [--range 0-63] [--out F.tsv]
        whole units: every function of the unit is scored at every N; one TSV row per function whose score
        moves (unit, at, addr, base score, best score, N list of the best, one score per N).  --out appends and a
        unit / at pair already in the file is skipped (resume).
  python tools/symsens.py --flags a.cpp [...] [--variants "NAME=-/O2,+/O1;..."] [--out F.tsv]
        residue flag sweep: the unit under each option variant ("-X" drops an option of the build command line,
        "+X" adds one); one row per function whose score moves under a variant.

  python tools/symsens.py --random a.cpp [...] [--samples 48] [--seed 1] [--out F.tsv]
        many-number case: each sample puts an independent random 0..63 pads before the .cpp, after each of its
        #include lines and at the top of every src header it reaches, so header symbols move against each other;
        one row per function that moves (score at base, best, samples at the best, score per sample).

Insertion points (--at): fn = just above the function's `// FUNCTION:` line; inc = after the last #include of the
.cpp; top = before everything in the .cpp; hdr:NAME.h = top of that header (after its guard), in a scratch copy of all
src headers; line:N = before line N of the .cpp.
Kinds (--kind): extern (`extern int x;`), func (`void f();`), typedef, fwd (`struct X;`), enumc (ONE enum with N
enumerators = N + 1 symbols), all one symbol per N except enumc.
Nothing is written to src/: all compiles are scratch copies under build/scratch-symsens/.  Scores come from the
permuter's scorer (tools/sx.py), the same one tieflip / fscore use; the N = 0 compile is the reference for every
delta (not the full build's number).  Needs one finished tools/cmp.sh.  Compiles run inside the machine-wide CPU
budget (tools/slots.py, class build) unless LR2_NOSLOT is set.
"""
import argparse
import glob
import os
import re
import shutil
import sys
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import sx  # noqa: E402

WORK = os.path.join(ROOT, 'build', 'scratch-symsens')
KINDS = {
	'extern': 'extern int symsens_pad_%d;',
	'func': 'void symsens_pad_%d();',
	'typedef': 'typedef int symsens_pad_%d;',
	'fwd': 'struct symsens_pad_%d;',
}
# Relative to the build's /O2 (cmake/lr2_flags.cmake; lay5). 'Ox' is the former build setting (/O2 minus /Gy).
DEFAULT_VARIANTS = ('O1=-/O2,+/O1;O2=;Ox=-/O2,+/Ox,+/Gf;O2Oy-=+/Oy-;O2Ob1=+/Ob1;O2Ob0=+/Ob0;'
                    'O2G5=+/G5;O2G6=+/G6;GX=+/GX;GX-=+/GX-;GR=+/GR;Op=+/Op;Oa=+/Oa;Ow=+/Ow;'
                    'noGf=-/O2,+/Ox,+/Gy;GF=+/GF;Zp1=+/Zp1;Og-Oi=-/O2,+/Og,+/Ot,+/Oy,+/Ob2,+/Gf,+/Gy;Os=+/Os;'
                    # variants that change the front end's symbol stream or debug records
                    'Zi=-/Z7,+/Zi;Zd=-/Z7,+/Zd;noZ=-/Z7;Gm=-/Z7,+/Zi,+/Gm;YX=+/YX;FIwin=+/FIwindows.h')


def pads(kind, n, tag=''):
	if kind == 'enumc':
		return ['enum symsens_e%s { %s };' % (tag, ', '.join('symsens_c%s_%d' % (tag, i) for i in range(n)))] if n else []
	return [KINDS[kind].replace('%d', tag + '%d') % i for i in range(n)]


def find_unit(addr):
	pat = re.compile(r'// FUNCTION: LEGORACERS2 0x0*%x\b' % addr, re.I)
	for f in sorted(os.listdir(os.path.join(ROOT, 'src'))):
		if f.endswith('.cpp') and f != 'stubs_auto.cpp':
			if pat.search(open(os.path.join(ROOT, 'src', f), errors='replace').read()):
				return f
	sys.exit('no FUNCTION annotation for 0x%x in src/*.cpp' % addr)


def insert(text, at, lines_new, addr=None):
	"""-> (cpp text, {header: text} or None)"""
	if not lines_new:
		return text, None
	lines = text.split('\n')
	if at == 'top':
		i = 0
	elif at == 'inc':
		inc = [k for k, l in enumerate(lines) if re.match(r'\s*#\s*include', l)]
		i = (inc[-1] + 1) if inc else 0
	elif at == 'fn':
		pat = re.compile(r'// FUNCTION: LEGORACERS2 0x0*%x\b' % addr, re.I)
		i = next(k for k, l in enumerate(lines) if pat.search(l))
	elif at.startswith('line:'):
		i = int(at[5:]) - 1
	elif at.startswith('hdr:'):
		hn = at[4:]
		ht = open(os.path.join(ROOT, 'src', hn), errors='replace', newline='').read().replace('\r\n', '\n').split('\n')
		j = 0
		for k, l in enumerate(ht[:40]):
			if re.match(r'\s*#\s*(define\s+\w+\s*$|pragma\s+once)', l):
				j = k + 1
				break
		return text, {hn: '\n'.join(ht[:j] + lines_new + ht[j:])}
	else:
		sys.exit('bad --at ' + at)
	return '\n'.join(lines[:i] + lines_new + lines[i:]), None


class Engine:
	def __init__(self, jobs=6):
		self.h = sx.Harness(ROOT, work=os.path.join(WORK, 'w%d' % os.getpid()))
		self.jobs = jobs
		self._hold = None

	def hold(self):
		if os.environ.get('LR2_NOSLOT'):
			import contextlib
			return contextlib.nullcontext()
		import slots
		return slots.hold(cpu=self.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build'))

	def text(self, unit):
		return open(self.h.src(unit), errors='replace', newline='').read().replace('\r\n', '\n')

	def one(self, unit, text, tag, headers=None, add=(), remove=()):
		src = self.h.src(unit)
		d = os.path.join(self.h.work, tag)
		if headers and not getattr(self, 'sparse', False):
			os.makedirs(d, exist_ok=True)
			for hp in glob.glob(os.path.join(ROOT, 'src', '*.h')) + glob.glob(os.path.join(ROOT, 'src', '*.inl')):
				b = os.path.basename(hp)
				if b not in headers:
					shutil.copyfile(hp, os.path.join(d, b))
		o = self.h.compile(src, text=text, tag=tag, headers=headers, add=add, remove=remove)
		if not o:
			return None
		try:
			sc = self.h.score_unit(src, o)
		except Exception as e:  # pylint: disable=broad-except
			sys.stderr.write('score failed %s %s: %s\n' % (unit, tag, e))
			sc = None
		shutil.rmtree(d, ignore_errors=True)
		return sc

	def run(self, jobs):
		"""jobs = [(key, unit, text, headers, add, remove)] -> {key: {addr: (ratio, eff)} or None}"""
		out = {}
		with self.hold():
			with ThreadPoolExecutor(self.jobs) as ex:
				def f(j):
					k, unit, text, headers, add, remove = j
					tag = re.sub(r'[^A-Za-z0-9]+', '_', '%s_%s' % (unit, k))
					return k, self.one(unit, text, tag, headers, add, remove)
				for k, sc in ex.map(f, jobs):
					out[k] = sc
		return out


def period(vec):
	n = len(vec)
	for p in range(1, n):
		if all(vec[i] == vec[i + p] for i in range(n - p)) and n - p >= p:
			return p
	return None


def fmt(v):
	return 'x' if v is None else ('%.2f' % (100 * v))


def sweep_unit(eng, unit, at, kind, rng, addr=None):
	"""-> (base {addr: (ratio, eff)}, {addr: [ratio per N]}, failed N list)"""
	text = eng.text(unit)
	jobs = []
	for n in rng:
		t, hd = insert(text, at, pads(kind, n), addr)
		jobs.append((n, unit, t, hd, (), ()))
	if 0 not in rng:
		jobs.append((0, unit, text, None, (), ()))
	res = eng.run(jobs)
	base = res.get(0)
	if base is None:
		return None, {}, list(rng)
	vec = {}
	for a in base:
		vec[a] = [(res[n][a][0] if res.get(n) and a in res[n] else None) for n in rng]
	return base, vec, [n for n in rng if res.get(n) is None]


def done_keys(path):
	keys = set()
	if path and os.path.exists(path):
		for l in open(path):
			p = l.rstrip('\n').split('\t')
			if len(p) >= 2:
				keys.add((p[0], p[1]))
	return keys


def cmd_units(a, eng, rng):
	done = done_keys(a.out)
	out = open(a.out, 'a') if a.out else sys.stdout
	for unit in a.unit:
		for at in a.at.split(','):
			if (unit, at) in done:
				continue
			t0 = time.time()
			try:
				base, vec, failed = sweep_unit(eng, unit, at, a.kind, rng)
			except Exception as e:  # pylint: disable=broad-except
				out.write('%s\t%s\tERROR\t%s\n' % (unit, at, str(e)[:200].replace('\n', ' ')))
				out.flush()
				continue
			if base is None:
				out.write('%s\t%s\tERROR\tbase compile failed\n' % (unit, at))
				out.flush()
				continue
			moved = 0
			for ad in sorted(vec):
				v = vec[ad]
				b = base[ad][0]
				if any(x is not None and abs(x - b) > 1e-9 for x in v):
					moved += 1
					ok = [x for x in v if x is not None]
					best = max(ok)
					out.write('%s\t%s\t0x%x\t%s\t%s\t%s\t%s\n' % (
						unit, at, ad, fmt(b), fmt(best), ','.join(str(n) for n, x in zip(rng, v) if x == best),
						' '.join(fmt(x) for x in v)))
			out.write('%s\t%s\tDONE\tfunctions=%d moved=%d failed=%d range=%d-%d kind=%s secs=%d\n' % (
				unit, at, len(base), moved, len(failed), rng[0], rng[-1], a.kind, time.time() - t0))
			out.flush()


INC_Q = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def header_closure(path, seen, order):
	try:
		t = open(path, errors='replace').read()
	except OSError:
		return
	for m in INC_Q.finditer(t):
		h = os.path.basename(m.group(1))
		if h not in seen and os.path.exists(os.path.join(ROOT, 'src', h)):
			seen.add(h)
			order.append(h)
			header_closure(os.path.join(ROOT, 'src', h), seen, order)


def random_variant(text, hdrs, rnd, tag):
	"""independent random pad counts 0..63 before the .cpp, after each of its #include lines and at the top of every
	src header it reaches: moves every header's symbols against every other's (the many-number case)."""
	lines = text.split('\n')
	out = pads('extern', rnd.randrange(64), '%s_t_' % tag)
	n = 0
	for l in lines:
		out.append(l)
		if re.match(r'\s*#\s*include', l):
			n += 1
			out += pads('extern', rnd.randrange(64), '%s_i%d_' % (tag, n))
	hd = {}
	for k, h in enumerate(hdrs):
		ht = open(os.path.join(ROOT, 'src', h), errors='replace', newline='').read().replace('\r\n', '\n').split('\n')
		j = 0
		for i, l in enumerate(ht[:40]):
			if re.match(r'\s*#\s*(define\s+\w+\s*$|pragma\s+once)', l):
				j = i + 1
				break
		hd[h] = '\n'.join(ht[:j] + pads('extern', rnd.randrange(64), '%s_h%d_' % (tag, k)) + ht[j:])
	return '\n'.join(out), hd


def cmd_random(a, eng):
	import random
	eng.sparse = True   # every header the unit reaches is written padded; the rest resolve from src/
	done = done_keys(a.out)
	out = open(a.out, 'a') if a.out else sys.stdout
	for unit in a.random:
		if (unit, 'random') in done:
			continue
		t0 = time.time()
		text = eng.text(unit)
		seen, hdrs = set(), []
		header_closure(eng.h.src(unit), seen, hdrs)
		rnd = random.Random(a.seed * 1000003 + sum(ord(c) for c in unit))
		jobs = [('base', unit, text, None, (), ())]
		for k in range(a.samples):
			t, hd = random_variant(text, hdrs, rnd, 'r%d' % k)
			jobs.append((k, unit, t, hd, (), ()))
		try:
			res = eng.run(jobs)
		except Exception as e:  # pylint: disable=broad-except
			out.write('%s\trandom\tERROR\t%s\n' % (unit, str(e)[:200].replace('\n', ' ')))
			out.flush()
			continue
		base = res.get('base')
		if base is None:
			out.write('%s\trandom\tERROR\tbase compile failed\n' % unit)
			out.flush()
			continue
		ok = [k for k in range(a.samples) if res.get(k) is not None]
		moved = 0
		for ad in sorted(base):
			v = [res[k][ad][0] for k in ok if ad in res[k]]
			b = base[ad][0]
			if any(abs(x - b) > 1e-9 for x in v):
				moved += 1
				best = max(v + [b])
				out.write('%s\trandom\t0x%x\t%s\t%s\t%d\t%s\n' % (
					unit, ad, fmt(b), fmt(best), sum(1 for x in v if x == best), ' '.join(fmt(x) for x in v)))
		out.write('%s\trandom\tDONE\tfunctions=%d moved=%d failed=%d samples=%d headers=%d secs=%d\n' % (
			unit, len(base), moved, a.samples - len(ok), a.samples, len(hdrs), time.time() - t0))
		out.flush()


def cmd_fn(a, eng, rng):
	addr = int(a.addr, 16)
	unit = find_unit(addr)
	at = a.at.split(',')[0]
	base, vec, failed = sweep_unit(eng, unit, at, a.kind, rng, addr)
	if base is None or addr not in base:
		sys.exit('0x%x not scored in %s (compile failed or not pairable)' % (addr, unit))
	v = vec[addr]
	print('0x%x in %s, pads %s at %s: N = 0 score %s' % (addr, unit, a.kind, at, fmt(base[addr][0])))
	for n, x in zip(rng, v):
		others = [o for o in vec if o != addr and vec[o][rng.index(n)] is not None and abs(vec[o][rng.index(n)] - base[o][0]) > 1e-9]
		drop = ['0x%x %s>%s' % (o, fmt(base[o][0]), fmt(vec[o][rng.index(n)])) for o in others if vec[o][rng.index(n)] < base[o][0]]
		print('%3d  %7s  others moved %d  %s' % (n, fmt(x), len(others), ' '.join(drop[:5])))
	ok = [x for x in v if x is not None]
	best = max(ok)
	print('best %s at N = %s' % (fmt(best), ','.join(str(n) for n, x in zip(rng, v) if x == best)))
	print('distinct scores %d; period %s' % (len(set(ok)), period(v) or 'none within the range (flat = 1)'))
	if failed:
		print('compile failed at N = %s' % failed)


def parse_variants(s):
	out = []
	for part in s.split(';'):
		if not part.strip():
			continue
		name, _, ops = part.partition('=')
		add = [o[1:] for o in ops.split(',') if o.startswith('+')]
		rem = [o[1:] for o in ops.split(',') if o.startswith('-')]
		out.append((name.strip(), add, rem))
	return out


def cmd_flags(a, eng):
	vs = parse_variants(a.variants or DEFAULT_VARIANTS)
	done = done_keys(a.out)
	out = open(a.out, 'a') if a.out else sys.stdout
	for unit in a.flags:
		if (unit, 'flags') in done:
			continue
		t0 = time.time()
		text = eng.text(unit)
		jobs = [('base', unit, text, None, (), ())] + [(n, unit, text, None, tuple(ad), tuple(rm)) for n, ad, rm in vs]
		try:
			res = eng.run(jobs)
		except Exception as e:  # pylint: disable=broad-except
			out.write('%s\tflags\tERROR\t%s\n' % (unit, str(e)[:200].replace('\n', ' ')))
			out.flush()
			continue
		base = res.get('base')
		if base is None:
			out.write('%s\tflags\tERROR\tbase compile failed\n' % unit)
			out.flush()
			continue
		for n, _ad, _rm in vs:
			sc = res.get(n)
			if sc is None:
				out.write('%s\tflags\tVARIANT\t%s\tcompile failed\n' % (unit, n))
				continue
			up = [(x, base[x][0], sc[x][0]) for x in base if x in sc and base[x][0] < 1 - 1e-9 and sc[x][0] >= base[x][0] + 0.02]
			up100 = [u for u in up if u[2] >= 1 - 1e-9]
			dn = [x for x in base if x in sc and sc[x][0] < base[x][0] - 1e-9]
			dn100 = [x for x in dn if base[x][0] >= 1 - 1e-9]
			same = sum(1 for x in base if x in sc and abs(sc[x][0] - base[x][0]) <= 1e-9)
			out.write('%s\tflags\tVARIANT\t%s\tsame=%d up2=%d to100=%d down=%d down_from100=%d\t%s\n' % (
				unit, n, same, len(up), len(up100), len(dn), len(dn100),
				' '.join('0x%x:%s>%s' % (x, fmt(b), fmt(s)) for x, b, s in sorted(up, key=lambda u: -u[2])[:12])))
		out.write('%s\tflags\tDONE\tfunctions=%d below100=%d secs=%d\n' % (
			unit, len(base), sum(1 for x in base if base[x][0] < 1 - 1e-9), time.time() - t0))
		out.flush()


def main():
	ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	ap.add_argument('addr', nargs='?')
	ap.add_argument('--unit', nargs='+')
	ap.add_argument('--flags', nargs='+')
	ap.add_argument('--variants')
	ap.add_argument('--at', default=None)
	ap.add_argument('--kind', default='extern', choices=sorted(KINDS) + ['enumc'])
	ap.add_argument('--range', default='0-63')
	ap.add_argument('--random', nargs='+', metavar='UNIT')
	ap.add_argument('--samples', type=int, default=48)
	ap.add_argument('--seed', type=int, default=1)
	ap.add_argument('--out')
	ap.add_argument('--jobs', type=int, default=6)
	a = ap.parse_args()
	lo, _, hi = a.range.partition('-')
	rng = list(range(int(lo), int(hi or lo) + 1))
	eng = Engine(a.jobs)
	try:
		if a.flags:
			cmd_flags(a, eng)
		elif a.random:
			cmd_random(a, eng)
		elif a.unit:
			a.at = a.at or 'inc,top'
			cmd_units(a, eng, rng)
		elif a.addr:
			a.at = a.at or 'fn'
			cmd_fn(a, eng, rng)
		else:
			ap.print_help()
	finally:
		shutil.rmtree(eng.h.work, ignore_errors=True)


if __name__ == '__main__':
	main()
