"""Scan every blob reachable from origin for copyright-risk content. Usage: python scan.py blobs.txt repo out.tsv"""
import re, subprocess, sys, collections

blobs_file, repo, out = sys.argv[1:4]
rows = [l.split(' ', 3) for l in open(blobs_file, encoding='utf-8', errors='replace').read().splitlines()]
PATS = {
    'ms_copyright': re.compile(rb'Copyright[^\n]{0,40}Microsoft', re.I),
    'other_copyright': re.compile(rb'(\(c\)|copyright)[^\n]{0,60}(lego|attention to detail|atd\b|interplay|electronic arts|sony|intel)', re.I),
    'any_copyright': re.compile(rb'copyright|\(c\) ?(19|20)\d\d|all rights reserved', re.I),
    'asm_dump': re.compile(rb'^\s*(0x)?[0-9a-f]{6,8}:?\s+([0-9a-f]{2} ){2,}', re.I | re.M),
    'asm_mnemonic_lines': re.compile(rb'^\s*(mov|push|call|lea|fld|fstp|jmp|jne|je|cmp|test)\s+[a-z\[]', re.I | re.M),
    'ps2_files': re.compile(rb'\.(elf|map)\b.*ps2|SLES_|SLUS_|SCES_', re.I),
    'quoted_original': re.compile(rb'original source|leaked|from the (lr3|drome|ps2) source', re.I),
    'long_strings': re.compile(rb'"[^"\n]{60,}"'),
    'base64ish': re.compile(rb'[A-Za-z0-9+/]{200,}'),
}
hits = collections.defaultdict(list)
p = subprocess.Popen(['git', '-C', repo, 'cat-file', '--batch'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
for typ, sha, size, path in rows:
    p.stdin.write(sha.encode() + b'\n'); p.stdin.flush()
    hdr = p.stdout.readline()
    n = int(hdr.split()[2])
    data = p.stdout.read(n); p.stdout.read(1)
    if b'\0' in data[:8000]:
        hits['BINARY'].append((path, sha, 1, ''))
    for k, rx in PATS.items():
        m = rx.findall(data) if k in ('asm_mnemonic_lines', 'asm_dump', 'long_strings') else None
        if m is not None:
            if len(m) >= (20 if k != 'long_strings' else 5):
                hits[k].append((path, sha, len(m), ''))
        else:
            mm = rx.search(data)
            if mm:
                s = data[max(0, mm.start() - 40):mm.end() + 60].decode('utf-8', 'replace').replace('\n', ' ').replace('\t', ' ')
                hits[k].append((path, sha, 1, s))
with open(out, 'w', encoding='utf-8') as f:
    for k, v in hits.items():
        for path, sha, n, s in v:
            f.write(f'{k}\t{path}\t{sha[:10]}\t{n}\t{s}\n')
for k, v in hits.items():
    print(k, 'blobs', len(v), 'paths', len({x[0] for x in v}))
