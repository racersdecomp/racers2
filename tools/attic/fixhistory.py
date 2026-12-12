#!/usr/bin/env python
"""fixhistory.py - mine git history for small source edits that produced a byte-matching function.

  fixhistory.py [--max-lines 14] [--out notes/match_cookbook.md] [--refresh]

Method (a proxy: there is no per-commit reccmp ledger):
  * target set = functions that are reccmp 100% NOW (notes/similar_cache/status.pkl, written by similar.py)
    and annotated in this tree's src/ (`// FUNCTION: LEGORACERS2 0x...`).
  * for every non-merge commit reachable from any branch (git log --all) that changed a src file, both blob
    versions are read (git cat-file --batch) and every annotated function body is compared.
  * for each target function the EARLIEST commit whose new body equals today's final body and whose old
    body differs (and is not an empty/STUB body) is "the commit that produced the matching body".
    Transitions with at most --max-lines changed lines are classified into idioms by token/line diffs
    (a function can carry several idiom tags).
Output: notes/match_cookbook.md (counts, 1-2 examples each, permuter pass coverage) and
notes/similar_cache/fixhistory.json (all transitions, for ad-hoc queries).
Only our own code is quoted.
"""
import argparse, collections, difflib, json, os, re, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import lr2ann
import similar

ANN = lr2ann.ANN


def bodies(text):
	"""addr -> (kind, body text from the annotation line to the closing brace)"""
	if 'LEGORACERS2' not in text:
		return {}
	code = lr2ann.strip_code(text)
	lines = text.split('\n')
	offs = [0]
	for ln in lines:
		offs.append(offs[-1] + len(ln) + 1)
	out = {}
	for n, ln in enumerate(lines, 1):
		m = ANN.match(ln)
		if not m or m.group(1) not in ('FUNCTION', 'STUB'):
			continue
		i = offs[n]
		j = code.find('{', i)
		k = code.find(';', i)
		if j < 0 or (0 <= k < j):
			continue
		depth, q = 0, j
		while q < len(code):
			c = code[q]
			if c == '{':
				depth += 1
			elif c == '}':
				depth -= 1
				if depth == 0:
					break
			q += 1
		out[int(m.group(2), 16)] = (m.group(1), text[offs[n]:q + 1])
	return out


def norm(body):
	"""strip comments, collapse whitespace"""
	code = lr2ann.strip_code(body)
	return re.sub(r'\s+', ' ', code).strip()


class Git:
	def __init__(self):
		self.p = subprocess.Popen(['git', '-C', ROOT, 'cat-file', '--batch'], stdin=subprocess.PIPE,
		                          stdout=subprocess.PIPE)
		self.cache = {}

	def blob(self, sha):
		if sha in self.cache:
			return self.cache[sha]
		self.p.stdin.write((sha + '\n').encode())
		self.p.stdin.flush()
		hdr = self.p.stdout.readline().split()
		if len(hdr) < 3:
			return ''
		n = int(hdr[2])
		data = self.p.stdout.read(n + 1)[:n]
		t = data.decode('latin-1')
		self.cache[sha] = t
		return t


def git(*a):
	return subprocess.check_output(['git', '-C', ROOT] + list(a), text=True, errors='replace')


def mine(refresh):
	cp = os.path.join(similar.CACHE, 'fixhistory.json')
	if os.path.exists(cp) and not refresh:
		return json.load(open(cp))
	status = similar.get_status()
	target = {a for a, (m, n, k) in status.items() if k == 'ok'}
	# today's bodies
	final = {}
	srcdir = os.path.join(ROOT, 'src')
	for f in lr2ann.source_files([srcdir]):
		for a, (kind, b) in bodies(open(f, encoding='latin-1').read()).items():
			if kind == 'FUNCTION' and a in target:
				final[a] = norm(b)
	print('target functions with a body today: %d' % len(final), file=sys.stderr)
	# commits (oldest first), per-commit changed src files
	log = git('log', '--all', '--no-merges', '--reverse', '--topo-order', '--raw', '--no-abbrev',
	          '--format=@@%H %ct %P%x09%s', '--', 'src')
	g = Git()
	found = {}  # addr -> transition (earliest wins)
	ncommit = 0
	cur = None
	items = []
	for ln in log.split('\n'):
		if ln.startswith('@@'):
			h, rest = ln[2:].split('\t', 1)
			parts = h.split()
			cur = {'sha': parts[0], 'time': int(parts[1]), 'msg': rest, 'files': []}
			items.append(cur)
		elif ln.startswith(':') and cur is not None:
			f = ln.split('\t')
			meta = f[0].split()
			path = f[-1]
			if path.endswith(('.cpp', '.h')) and meta[4] in ('M', 'A'):
				cur['files'].append((path, meta[2], meta[3]))
	items.sort(key=lambda c: c['time'])
	for c in items:
		ncommit += 1
		c['nchanged'] = 0
		pend = []
		for path, old, new in c['files']:
			if set(old) == {'0'}:
				continue
			ob = bodies(g.blob(old))
			nb = bodies(g.blob(new))
			for a, (kind, body) in nb.items():
				if a in ob and norm(ob[a][1]) != norm(body):
					c['nchanged'] += 1
				if a not in final or a in found or a not in ob:
					continue
				if norm(body) != final[a]:
					continue
				ok, obody = ob[a]
				if ok == 'STUB' or norm(obody) == final[a]:
					continue
				# strip the annotation + signature noise: keep as is
				found[a] = {'addr': a, 'sha': c['sha'], 'msg': c['msg'], 'file': path,
				            'old': obody, 'new': body, 'oldkind': ok, 'c': c}
	print('%d commits scanned, %d functions with a recorded final transition' % (ncommit, len(found)),
	      file=sys.stderr)
	res = list(found.values())
	for r in res:
		r['nchanged'] = r.pop('c')['nchanged']
	json.dump(res, open(cp, 'w'))
	return res


# ------------------------------------------------------------------------------------- classification
TOK = re.compile(r'0x[0-9a-fA-F]+|\d+\.?\d*f?|[A-Za-z_]\w*|<<=|>>=|->|<<|>>|<=|>=|==|!=|&&|\|\||\+\+|--|[-+*/%&|^]=|.')
TYPES = {'int', 'unsigned', 'short', 'char', 'long', 'float', 'double', 'void', 'DWORD', 'BYTE', 'WORD',
         'bool', 'signed', 'size_t', 'const'}
CMP = {'<', '>', '<=', '>=', '==', '!='}
DECL = re.compile(r'^\s*(?:const\s+)?(?:unsigned\s+|signed\s+)?(?:int|short|char|long|float|double|DWORD|BYTE|WORD|'
                  r'bool|[A-Za-z_]\w*\s*\*|[cs][A-Z]\w*)\b[\s\*]*[A-Za-z_]\w*\s*(?:=[^;]*)?;\s*$')


def toks(s):
	return [t for t in TOK.findall(lr2ann.strip_code(s)) if not t.isspace()]


def lines_of(body):
	code = lr2ann.strip_code(body)
	return [re.sub(r'\s+', ' ', l).strip() for l in code.split('\n')
	        if l.strip() and not l.strip().startswith('//') and l.strip() not in ('{', '}')]


def classify(old, new):
	"""-> (set of idiom tags, changed line count)"""
	# drop the annotation/signature lines: compare from the first '{'
	oi, ni = old.find('{'), new.find('{')
	sigold, signew = old[:oi], new[:ni]
	o, n = old[oi:], new[ni:]
	lo, ln = lines_of(o), lines_of(n)
	sm = difflib.SequenceMatcher(None, lo, ln, autojunk=False)
	changed = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal')
	tags = set()
	to, tn = toks(o), toks(n)
	co, cn = collections.Counter(to), collections.Counter(tn)
	rem, add = co - cn, cn - co
	if sorted(lo) == sorted(ln) and lo != ln:
		moved = [l for l in set(lo) if DECL.match(l)]
		decl_only = all(DECL.match(l) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal' for l in lo[i1:i2])
		tags.add('declaration order' if decl_only else 'statement reorder')
	elif not rem and not add and to != tn:
		tags.add('operand/term order (same tokens)')
	if rem or add:
		remk, addk = set(rem), set(add)
		if remk <= CMP | {'!', '(', ')', 'if', 'else', '{', '}'} and addk <= CMP | {'!', '(', ')', 'if', 'else', '{', '}'} \
				and (remk & CMP or addk & CMP):
			tags.add('comparison flip/negation')
		if (remk | addk) & TYPES and not (remk | addk) - TYPES - {'(', ')', '*', 'const', 'unsigned'} - set(
				t for t in remk | addk if t[0].isdigit() or t in ('0',)):
			tags.add('cast/type change')
		elif addk & TYPES or remk & TYPES:
			tags.add('cast/type change')
		if sum(1 for l in ln if DECL.match(l)) > sum(1 for l in lo if DECL.match(l)):
			tags.add('temp/local introduced')
		elif sum(1 for l in ln if DECL.match(l)) < sum(1 for l in lo if DECL.match(l)):
			tags.add('temp/local removed')
		loops = lambda c: (c['for'], c['while'], c['do'])
		if loops(co) != loops(cn):
			tags.add('loop form')
		if co['return'] != cn['return']:
			tags.add('return structure (early return / single exit)')
		if co['else'] != cn['else'] and co['if'] == cn['if']:
			tags.add('else / branch layout')
		if co['goto'] != cn['goto']:
			tags.add('goto')
		if co['!'] + co['0'] != cn['!'] + cn['0'] and (remk | addk) <= {'!', '0', '==', '!=', '(', ')'}:
			tags.add('condition style (x vs x != 0 / !x)')
		nums = lambda s: {t for t in s if t[0].isdigit()}
		idr = lambda s: {t for t in s if re.match(r'[A-Za-z_]', t) and t not in TYPES}
		if (nums(remk) or nums(addk)) and not idr(remk) and not idr(addk):
			tags.add('constant / literal change')
		ident = bool(idr(remk) or idr(addk)) and not (remk | addk) & {'if', 'for', 'while', 'return', 'else', 'goto'}
		fn = lambda c: sum(v for k, v in c.items() if k == '(')
		if abs(fn(co) - fn(cn)) >= 2 and not tags & {'comparison flip/negation'}:
			tags.add('call inlined/outlined or expression split/merged')
		if '[' in remk | addk:
			tags.add('index / pointer / member access form')
		if '++' in remk | addk or '--' in remk | addk or any(t in ('+=', '-=', '*=', '/=', '|=', '&=', '^=', '<<=', '>>=') for t in remk | addk):
			tags.add('increment / compound-assign form')
		if ident and not tags:
			tags.add('different variable / member / callee')
	if norm(sigold) != norm(signew):
		tags.add('signature change')
	if not tags:
		tags.add('other')
	return tags, changed


COVER = {
	'declaration order': 'yes (reorder_decls, move_decl)',
	'statement reorder': 'NO (independent statements; only decls move)',
	'operand/term order (same tokens)': 'partly (commute: pure int/ptr + * & | ^ == !=; no reassociation, no fp)',
	'comparison flip/negation': 'yes (flip_compare, swap_if_else)',
	'cast/type change': 'partly (local_type, add_cast, --unsafe only)',
	'temp/local introduced': 'yes (hoist_temp, split_merge_decl)',
	'temp/local removed': 'yes (inline_temp)',
	'loop form': 'yes (loop_form; no pointer-walk <-> index)',
	'return structure (early return / single exit)': 'partly (early_return simple form)',
	'else / branch layout': 'partly (swap_if_else, and_chain, ternary)',
	'goto': 'NO',
	'condition style (x vs x != 0 / !x)': 'yes (cond_style)',
	'constant / literal change': 'NO (semantic: offsets/constants)',
	'different variable / member / callee': 'NO (semantic choice; similar.py shows the cousin operands)',
	'call inlined/outlined or expression split/merged': 'NO (inline-helper <-> expanded)',
	'index / pointer / member access form': 'partly (index_form p[i] <-> *(p+i))',
	'increment / compound-assign form': 'yes (incdec, compound_assign)',
	'signature change': 'NO (outside body)',
	'other': '-',
}


def main():
	ap = argparse.ArgumentParser()
	ap.add_argument('--max-lines', type=int, default=14)
	ap.add_argument('--out', default=os.path.join(similar.SHARED, 'notes', 'match_cookbook.md'))
	ap.add_argument('--max-funcs', type=int, default=12, help='ignore bulk commits that changed more functions')
	ap.add_argument('--refresh', action='store_true')
	args = ap.parse_args()
	t0 = time.time()
	res = mine(args.refresh)
	small = []
	nall = len(res)
	res = [r for r in res if r['nchanged'] <= args.max_funcs and not re.match(r'(Integrate|Merge)', r['msg'])]
	for r in res:
		tags, ch = classify(r['old'], r['new'])
		r['tags'], r['changed'] = sorted(tags), ch
		if ch <= args.max_lines and ch > 0:
			small.append(r)
	cnt = collections.Counter(t for r in small for t in r['tags'])
	ex = collections.defaultdict(list)
	for r in sorted(small, key=lambda r: (len(r['tags']), r['changed'])):
		for t in r['tags']:
			ex[t].append(r)
	histo = collections.Counter(min(r['changed'], 30) for r in res)
	out = []
	W = out.append
	W('# Match cookbook: what small source edits turned into 100% (tools/fixhistory.py)')
	W('')
	W('Mined from git history (all branches, non-merge commits). Proxy for reached-100: the function is reccmp 100%%'
	  ' today and the commit shown is the earliest one whose new body equals today\'s body while the old body'
	  ' differed and was not a STUB. Bulk commits (more than %d functions changed, "Integrate"/"Merge") are dropped'
	  ' (%d of %d transitions kept). %d functions have such a transition; %d of them changed <= %d lines'
	  ' (the rest are first full implementations or big rewrites). Tags are heuristic token/line diffs; a'
	  ' function may carry several. Regenerate: `python tools/fixhistory.py --refresh`.' % (args.max_funcs, len(res), nall, len(res), len(small),
	                                                                                         args.max_lines))
	W('')
	W('| idiom | functions | permuter coverage (notes/permuter.md, 19 passes) |')
	W('|---|---|---|')
	for t, c in cnt.most_common():
		W('| %s | %d | %s |' % (t, c, COVER.get(t, '-')))
	W('')
	W('Size of the changing edit (changed lines): ' + ', '.join('%s:%d' % (('%d+' % k if k == 30 else k), v)
	                                                            for k, v in sorted(histo.items())[:14]))
	W('')
	W('Reading it: most winning edits are NOT pure reshuffles. The dominant ones change what the code says: which')
	W('member/callee/global is used, a cast or local type, inline helper vs expanded call (FUN_inline_*), loop')
	W('form (do/while with pointer walk vs for with index), a temp for a repeated load. Pure ordering idioms')
	W('(operand order, decl order, comparison flip) are a small share. For the permuter this means the next')
	W('passes with payoff are: cast/type variants on call arguments and locals (make local_type/add_cast safe')
	W('by checking sizes), inline-helper <-> expanded, pointer-walk <-> index loops, temp introduction for')
	W('repeated member loads, and `T& x = obj->m` vs `T x = obj->m`.')
	W('')
	W('## Examples (own code, fewest tags / smallest diffs first)')
	for t, c in cnt.most_common():
		if t == 'other':
			continue
		W('')
		W('### %s (%d)' % (t, c))
		shown = 0
		for r in ex[t]:
			shown += 1
			if shown > 1:
				break
			W('`%s` 0x%x (%s): %s' % (r['sha'][:7], r['addr'], r['file'], r['msg'][:70]))
			d = difflib.unified_diff(r['old'].split('\n'), r['new'].split('\n'), lineterm='', n=0)
			dl = [l for l in d if not l.startswith(('---', '+++', '@@'))][:6]
			W('```')
			out.extend(l.replace('\t', '  ') for l in dl)
			W('```')
	# not-covered summary
	W('')
	W('## Pass wishlist for the permuter (idioms not covered, by frequency)')
	for t, c in cnt.most_common():
		cov = COVER.get(t, '-')
		if cov.startswith(('NO', 'partly')):
			W('- %s (%d): %s' % (t, c, cov))
	open(args.out, 'w', encoding='utf-8').write('\n'.join(out) + '\n')
	print('wrote %s (%d lines) in %.0fs' % (args.out, len(out), time.time() - t0))
	print('transitions %d, small %d' % (len(res), len(small)))
	for t, c in cnt.most_common():
		print('  %4d %s' % (c, t))


if __name__ == '__main__':
	main()
