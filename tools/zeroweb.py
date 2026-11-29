#!/usr/bin/env python
"""Find the two fx11 signatures tree-wide (notes/workers/fx11.md, state_of_the_art ZERO-PIECE / ESCAPE-BARRIER):

 ZERO   the original and ours materialise the constant 0 a different number of times: one side holds one zero
        register for a long stretch, the other makes a fresh `xor r, r` (or stores an immediate 0) per block.
        orig>ours = ours holds ONE zero where the original splits it (the const-0 piece of the allocator is coloured
        with benefit exactly 1 in ours: one counted dword zero store too many, or one split round too few).
        ours>orig = the reverse.
 STORE  a memory store with the same destination text sits on the other side of a call in the original than in
        ours. orig-after = the original could not move the store above the call (the destination escapes: its
        address, or the address of another member of the same aggregate, reaches a non-inlined call); ours-after
        = ours has an escape the original does not.

usage (from a worktree root, after tools/cmp.sh, with tools/env.sh sourced):
  python tools/zeroweb.py [--min 0.3] [--out zeroweb.txt] [--zero-min 2]
Reads the diffs in build/reccmp.json (written by cmp.sh; one pass, seconds) for every non-library function below
100% and prints
  addr  name  score  Z(orig/ours)  S(orig-after/ours-after)  flags"""
import argparse, json, os, re, subprocess, tempfile
import builddir

ANSI = re.compile(r'\x1b\[[0-9;]*m')
LINE = re.compile(r'^\s*(?:0x[0-9a-f]+)?\s*:?\s*([-+ ])\s*(?:0x[0-9a-f]+\s+)?(.*)$')
XOR = re.compile(r'^xor (e?[a-ds][xip]|[a-d]l), \1$')
IMM0 = re.compile(r'^(?:mov|push) .*(?:, 0|^push 0)$')
FRAME = re.compile(r'\[(?:esp|ebp)(?: [-+] 0x[0-9a-f]+)?\]')
VALKEY = False
FRAMEONLY = False
SHOW = False
HUNK = [0]
STORE = re.compile(r'^mov ((?:dword|word|byte) ptr \[[^\]]+\]), (.+)$')


def analyse(text):
    """-> (zero_orig, zero_ours, store_orig_after, store_ours_after)"""
    zo = zu = 0
    so = su = 0
    co = cu = 0                 # calls seen in this hunk, per side
    po, pu = {}, {}             # store destination -> [call counts] in this hunk

    def flush():
        nonlocal so, su
        for d, lo in po.items():
            lu = pu.get(d)
            if not lu:
                continue
            for a, b in zip(sorted(lo), sorted(lu)):
                if a != b and SHOW:
                    print('   pair %s  orig after %d call(s), ours after %d (hunk %d)' % (d, a, b, HUNK[0]))
                if a > b:
                    so += 1
                elif b > a:
                    su += 1
        po.clear(); pu.clear()

    for raw in text.splitlines():
        if raw.startswith('@@') or not raw.strip():
            flush(); co = cu = 0
            HUNK[0] += 1
            continue
        m = LINE.match(raw)
        if not m:
            continue
        side = m.group(1)
        ins = re.sub(r'\t\(.*$', '', m.group(2)).strip()
        if not ins:
            continue
        if ins.startswith('call'):
            if side in ' -':
                co += 1
            if side in ' +':
                cu += 1
            continue
        if side == ' ':
            continue
        z = bool(XOR.match(ins)) or ins == 'push 0' or bool(re.match(r'^mov .*\], 0$', ins))
        if side == '-':
            zo += z
        else:
            zu += z
        s = STORE.match(ins)
        if s and not s.group(1).endswith('[esp]'):
            key = s.group(1)
            if FRAMEONLY and not FRAME.search(key):
                continue
            if VALKEY and FRAME.search(key):
                # frame slot: key by the stored value, so a shifted frame offset still pairs (--by-value)
                key = 'frame<-' + s.group(2)
            (po if side == '-' else pu).setdefault(key, []).append(co if side == '-' else cu)
    flush()
    return zo, zu, so, su


def text_of(diff):
    """the JSON report's diff ([[hunk header, [{both: rows} | {orig: rows, recomp: rows}]], ...]) as sign-prefixed text"""
    out = []
    for hdr, groups in diff or []:
        out.append('@@')
        for g in groups:
            for r in g.get('both', []):
                out.append(': ' + r[1])
            for r in g.get('orig', []):
                out.append(': -' + r[1])
            for r in g.get('recomp', []):
                out.append(': +' + r[1])
    return '\n'.join(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--min', type=float, default=0.3)
    ap.add_argument('--json', help='reccmp JSON report with diffs (default: BUILD/reccmp.json)')
    ap.add_argument('--zero-min', type=int, default=2, help='report when |orig - ours| zero materialisations >= N')
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--out')
    ap.add_argument('--by-value', action='store_true',
                    help='pair stack-slot stores by stored value instead of destination text (frame shifts)')
    ap.add_argument('--frame-only', action='store_true', help='STORE test on stack-frame slots only (escape barrier)')
    ap.add_argument('--show', help='print the store pairs of this one function (0xADDR)')
    a = ap.parse_args()
    global VALKEY, FRAMEONLY, SHOW
    VALKEY = a.by_value
    FRAMEONLY = a.frame_only
    js = a.json or os.path.join(a.build, 'reccmp.json')
    if not os.path.exists(js):
        js = os.path.join(tempfile.gettempdir(), 'zeroweb.json')
        subprocess.run(['reccmp-reccmp', '--target', 'LEGORACERS2', '--json', js], cwd=a.build, capture_output=True)
    ents = [e for e in json.load(open(js))['data']
            if str(e.get('library')) != 'True' and a.min <= float(e['matching']) < 1.0]
    names = {e['address']: (e['name'], float(e['matching'])) for e in ents}
    res = []
    if a.show:
        ents = [e for e in ents if e['address'] == a.show.lower()]
        SHOW = True
    for e in ents:
        addr = e['address']
        zo, zu, so, su = analyse(text_of(e.get('diff')))
        flags = []
        if zo - zu >= a.zero_min:
            flags.append('ZERO:orig-splits')
        elif zu - zo >= a.zero_min:
            flags.append('ZERO:ours-splits')
        if so:
            flags.append('STORE:orig-after-call')
        if su:
            flags.append('STORE:ours-after-call')
        if flags:
            res.append((names[addr][1], addr, names[addr][0], zo, zu, so, su, ' '.join(flags)))
    res.sort(reverse=True)
    lines = ['%s  %-44s %5.1f%%  Z=%d/%d  S=%d/%d  %s' % (r[1], r[2][:44], r[0] * 100, r[3], r[4], r[5], r[6], r[7])
             for r in res]
    print('\n'.join(lines))
    print('%d of %d non-exact functions flagged' % (len(res), len(names)))
    if a.out:
        open(a.out, 'w').write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
