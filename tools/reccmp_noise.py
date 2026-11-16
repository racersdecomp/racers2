"""Known reccmp false drops: a function whose bytes are identical but whose score falls below 100% only because an
integer immediate happens to equal the address of one of OUR functions (reccmp then reads the immediate as a
reference to that function and the instructions no longer compare equal). The list is tools/reccmp_const_imm.txt
(`0xFUNC  0xIMMEDIATE  reason`). normalize(entries) lifts the `matching` of a listed function that scores in
[0.90, 1.0) to 1.0, so the regression checks (precheck e / t, ship, ordercheck, progress history) ignore the flip.
A listed function that really drops (below 0.90) is still reported. Add an entry only after checking the diff:
the only differing instruction pair must be the immediate."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
LIST = os.path.join(HERE, 'reccmp_const_imm.txt')
FLOOR = 0.90


def load_list():
	out = {}
	if os.path.isfile(LIST):
		for ln in open(LIST, encoding='utf-8'):
			ln = ln.split('#', 1)[0].strip()
			if ln:
				p = ln.split(None, 2)
				out[int(p[0], 16)] = (int(p[1], 16), p[2] if len(p) > 2 else '')
	return out


def normalize(entries):
	"""entries: the reccmp JSON 'data' list; returns it with listed false drops lifted to 1.0 (in place)."""
	known = load_list()
	if known:
		for e in entries:
			m = e.get('matching')
			if m is not None and FLOOR <= m < 1.0 and e.get('type') == 1:
				try:
					a = int(e['address'], 16)
				except (KeyError, ValueError, TypeError):
					continue
				if a in known:
					e['matching'] = 1.0
	return entries
