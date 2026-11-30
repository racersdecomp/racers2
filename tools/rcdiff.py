"""diff two reccmp.json: python rcdiff.py BASE NEW [--top N]  -> counts and largest drops / gains."""
import json, sys
def load(p):
    return {e['address']: e for e in json.load(open(p))['data']}
a, b = load(sys.argv[1]), load(sys.argv[2])
top = int(sys.argv[sys.argv.index('--top') + 1]) if '--top' in sys.argv else 15
ch = []
for k, e in b.items():
    o = a.get(k)
    if not o: continue
    d = e.get('matching', 0) - o.get('matching', 0)
    if abs(d) > 1e-9: ch.append((d, k, e.get('name', ''), o.get('matching', 0), e.get('matching', 0)))
up = [c for c in ch if c[0] > 0]; dn = [c for c in ch if c[0] < 0]
full_gain = [c for c in up if c[4] >= 1.0]; full_loss = [c for c in dn if c[3] >= 1.0]
print('changed %d: up %d (to 100%%: %d)  down %d (from 100%%: %d)  net sum %+.2f pts' % (
    len(ch), len(up), len(full_gain), len(dn), len(full_loss), 100 * sum(c[0] for c in ch)))
print('missing in new: %d' % len([k for k in a if k not in b]))
for title, lst in (('GAINS', sorted(up, reverse=True)), ('DROPS', sorted(dn))):
    print(title)
    for d, k, n, x, y in lst[:top]: print('  %s %-48s %6.2f -> %6.2f' % (k, n[:48], 100 * x, 100 * y))
