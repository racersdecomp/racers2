"""strmcmp.py - compare the strmbase rows of notes/library_functions.csv against a prebuilt STRMBASE.LIB.

usage: python tools/strmcmp.py [lib] [-v]
For each strmbase row with a real (mangled) name, find the same-named function in the library and compare it with the
exe bytes at the row's address, relocations masked (the libmatch method).  Prints exact / size-differs / bytes-differ /
missing counts and, with -v, one line per non-exact row (first differing offset, sizes).  Derived facts only.
"""
import csv, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import libmatch as L

def main():
	args = [a for a in sys.argv[1:] if not a.startswith('-')]
	verbose = '-v' in sys.argv
	lib = args[0] if args else os.path.join(L.VC, 'STRMBASE.LIB')
	funcs, _ = L.extract_functions(lib)
	byname = {}
	for f in funcs:
		byname.setdefault(f.name, []).append(f)
	text = L.Text(L.EXE)
	rows = [r for r in csv.DictReader(open(os.path.join(L.ROOT, 'notes', 'library_functions.csv')))
		if r['library'].startswith('strmbase')]
	cnt = {}
	for r in rows:
		addr = int(r['address'], 16)
		names = r['name'].split('|')
		cands = [f for n in names for f in byname.get(n, [])]
		if not cands:
			st = 'noname' if ('unidentified' in r['name'] or 'inline' in r['member'] or not r['name'].startswith('?')) else 'missing'
			# also try undecorated lookup by csv name is impossible; report
			cnt[st] = cnt.get(st, 0) + 1
			if verbose and st == 'missing' or (verbose and r['match'] != 'exact'):
				print('%s %-9s %s' % (r['address'], st, r['name'][:70]))
			continue
		best = None
		for f in cands:
			if text.matches_at(f.pattern, addr - 0 if False else addr):  # addr is a VA; start==RVA
				pass
		res = None
		for f in cands:
			s = addr - L.BASE
			if text.matches_at(f.pattern, s):
				res = ('exact', f, -1)
				break
			n = min(len(f.pattern), int(r['size']))
			diff = [k for k in range(n) if f.pattern[k] != L.WILD and text.data[s + k] != f.pattern[k]]
			cur = ('size' if not diff else 'bytes', f, diff[0] if diff else -1, len(diff))
			if best is None or len(diff) < best[3] if len(cur) > 3 else False:
				best = cur
			if res is None:
				res = cur
		cnt[res[0]] = cnt.get(res[0], 0) + 1
		if verbose and (res[0] != 'exact' or r['match'] != 'exact'):
			f = res[1]
			print('%s %-6s csv=%s libsize=%d rowsize=%s first=%s %s' % (r['address'], res[0], r['match'], len(f.pattern), r['size'], res[2], f.name[:60]))
	print(len(rows), 'strmbase rows;', cnt)

main()
