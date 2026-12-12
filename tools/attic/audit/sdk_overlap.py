"""Count lines in pushed blobs that appear verbatim in Microsoft SDK / CRT / MFC sources.
Usage: python scan2.py blobs.txt repo out.tsv refdir..."""
import os, re, subprocess, sys, collections

blobs_file, repo, out, *refdirs = sys.argv[1:]
EXT = ('.c', '.cpp', '.h', '.hpp', '.inl', '.cxx', '')
def norm(l):
    return re.sub(rb'\s+', b' ', l.strip())
ref = {}
for d in refdirs:
    for root, _, files in os.walk(d):
        for fn in files:
            if os.path.splitext(fn)[1].lower() not in EXT:
                continue
            p = os.path.join(root, fn)
            try:
                data = open(p, 'rb').read()
            except OSError:
                continue
            if b'\0' in data[:4000]:
                continue
            for l in data.splitlines():
                n = norm(l)
                if len(n) >= 40 and not n.startswith((b'#include', b'//=', b'// ---', b'/* ---')):
                    ref.setdefault(n, os.path.relpath(p, d))
print('ref lines', len(ref))
rows = [l.split(' ', 3) for l in open(blobs_file, encoding='utf-8', errors='replace').read().splitlines()]
p = subprocess.Popen(['git', '-C', repo, 'cat-file', '--batch'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
res = []
for typ, sha, size, path in rows:
    p.stdin.write(sha.encode() + b'\n'); p.stdin.flush()
    n = int(p.stdout.readline().split()[2]); data = p.stdout.read(n); p.stdout.read(1)
    if path.startswith('third_party/xiph') or not path.endswith(('.c', '.cpp', '.h', '.md', '.txt', '.inl')):
        continue
    src = collections.Counter()
    hit = 0
    for l in data.splitlines():
        k = norm(l)
        if len(k) >= 40 and k in ref:
            hit += 1; src[ref[k]] += 1
    if hit >= 15:
        res.append((hit, path, sha[:10], ','.join(f'{a}:{b}' for a, b in src.most_common(3))))
res.sort(reverse=True)
with open(out, 'w', encoding='utf-8') as f:
    for r in res:
        f.write('\t'.join(map(str, r)) + '\n')
best = {}
for hit, path, sha, s in res:
    if path not in best or best[path][0] < hit:
        best[path] = (hit, sha, s)
for path, (hit, sha, s) in sorted(best.items(), key=lambda x: -x[1][0]):
    print(f'{hit:5} {path} {sha} {s[:120]}')
