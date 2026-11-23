"""titrate.py DIR FUNC ANCHOR TEMPLATE K [K ...] [--count SUB] [--header h ...] [--unit display.cpp]

Inline-threshold titration (black box, unmodified cl via tools/inlprobe.py --calls):
copies DIR (unit + headers) to a temp dir, inserts TEMPLATE repeated k times (with {i} = 0..k-1) right after
ANCHOR in the unit (or in a header given as FILE:ANCHOR), compiles, and prints how many calls in FUNC contain SUB
(default ??_H = the vector constructor iterator kept out of line). Shows at which k an inline decision flips.
Templates: a plain store (`m_x = {i};`) adds caller size only; `inlsite{i}();` with an empty inline adds candidate
sites (a probe device, not source). Prints the full call pattern with --show.
"""
import os
import shutil
import subprocess
import sys
import tempfile

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-titrate')
os.makedirs(HERE, exist_ok=True)


def main():
    args = sys.argv[1:]
    opts = {'--count': '??_H', '--unit': 'display.cpp'}
    headers, show, pos = [], False, []
    i = 0
    while i < len(args):
        if args[i] in ('--count', '--unit'):
            opts[args[i]] = args[i + 1]
            i += 2
        elif args[i] == '--header':
            headers.append(args[i + 1])
            i += 2
        elif args[i] == '--show':
            show = True
            i += 1
        else:
            pos.append(args[i])
            i += 1
    d, func, anchor, tmpl = pos[:4]
    ks = [int(k) for k in pos[4:]]
    target = opts['--unit']
    if ':' in anchor and anchor.split(':', 1)[0].endswith(('.h', '.cpp')):
        target, anchor = anchor.split(':', 1)
    anchor = anchor.replace('\\n', '\n').replace('\\t', '\t')
    tmpl = tmpl.replace('\\n', '\n').replace('\\t', '\t')
    for k in ks:
        w = tempfile.mkdtemp(prefix='titrate_')
        try:
            for f in os.listdir(d):
                if os.path.isfile(os.path.join(d, f)):
                    shutil.copy(os.path.join(d, f), w)
            p = os.path.join(w, target)
            t = open(p).read()
            if t.count(anchor) != 1:
                sys.exit('anchor found %d times in %s' % (t.count(anchor), target))
            t = t.replace(anchor, anchor + ''.join(tmpl.format(i=j) for j in range(k)), 1)
            open(p, 'w').write(t)
            cmd = [sys.executable, os.path.join(ROOT, 'tools', 'inlprobe.py'), opts['--unit'], '--src', w, '--calls', func]
            for h in headers:
                cmd += ['--header', h]
            r = subprocess.run(cmd, capture_output=True, text=True)
            lines = [l.strip() for l in r.stdout.splitlines() if l.startswith('  ')]
            if r.returncode:
                print('k=%d FAILED %s' % (k, (r.stdout + r.stderr)[-400:]))
                continue
            print('k=%-3d %s=%d calls=%d' % (k, opts['--count'], sum(opts['--count'] in l for l in lines), len(lines)))
            if show:
                for l in lines:
                    print('      ' + l)
        finally:
            shutil.rmtree(w, ignore_errors=True)


if __name__ == '__main__':
    main()
