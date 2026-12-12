"""joinreload.py - find functions whose ORIGINAL stores a stack slot and reloads it straight away (fr1, 2026-12-05).

  python tools/joinreload.py [--json build/reccmp.json] [--min 0] [--max 100] [-v]

Signature (orig side of reccmp's diff): `mov [slot], R` followed within three instructions (no call) by `mov R2, [slot]`,
where at least one of the two instructions is missing from our code. With no call or aliasing store in between c2
would forward the value, so the pair means the slot is a value c2 keeps in MEMORY at that point:
  * the return temporary of an INLINE function with several `return`s (stored on every arm, reloaded at the join):
    0x423a30 79.04 -> 97.37 by moving the search loop into an inline with three returns (fr1);
  * a variable that lost its register and has a register piece ending at the join (xr46 rule).
Try the inline form first: it also takes the helper's references out of the caller variable's priority.
A pair our code also has in the same hunk (only the slot number differs) is not counted.
Prints one row per function: address, score, unmatched-size estimate, number of pairs, first pair. Reads the diff
reccmp wrote into build/reccmp.json (tools/cmp.sh), so only hunks with a difference are seen.
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
STORE = re.compile(r'^mov (?:dword ptr )?\[((?:esp|ebp) [-+] 0x[0-9a-f]+|esp|ebp)\], (e[a-ds][xip])$')
WINDOW = 3     # instructions after the store searched for the reload (no call in between)
LOAD = re.compile(r'^mov (e[a-ds][xip]), (?:dword ptr )?\[((?:esp|ebp) [-+] 0x[0-9a-f]+|esp|ebp)\]$')


def instr(text):
    """reccmp line -> bare instruction text (address prefix and source-line suffix removed)"""
    t = text.split('\t')[0].strip()
    t = re.sub(r'^0x[0-9a-f]+ : ', '', t)
    return t.strip()


def side_stream(hunk, side):
    """-> [(instruction, only_on_this_side)] of one side ('orig' / 'recomp') of one diff hunk"""
    out = []
    for grp in hunk:
        if isinstance(grp, dict):
            for a in grp.get('both', []) or []:      # [orig addr, text, recomp addr]
                out.append((instr(a[1]), False))
            for a in grp.get(side, []) or []:        # [addr, text]
                out.append((instr(a[1]), True))
    return out


def lines_of(diff):
    """yields (orig stream, recomp stream) per hunk of reccmp's json diff"""
    for hunk in diff or []:
        body = hunk[1] if isinstance(hunk, (list, tuple)) and len(hunk) == 2 and not isinstance(hunk[1], str) else hunk
        if isinstance(body, list) and body and isinstance(body[0], dict):
            yield side_stream(body, 'orig'), side_stream(body, 'recomp')


def stream_pairs(stream):
    """-> [(store reg, load reg, text, differs)] store + reload of one slot within WINDOW instructions, no call between"""
    found = []
    for i, (a, ao) in enumerate(stream):
        ms = STORE.match(a)
        if not ms:
            continue
        for b, bo in stream[i + 1:i + 1 + WINDOW]:
            if b.startswith('call'):
                break
            ml = LOAD.match(b)
            if ml and ml.group(2) == ms.group(1):
                found.append((ms.group(2), ml.group(1), '%s ; %s' % (a, b), ao or bo))
                break
    return found


def pairs(diff):
    """orig-side pairs that our side of the same hunk does not also have (a renumbered slot is not a finding)"""
    found = []
    for orig, recomp in lines_of(diff):
        ours = len(stream_pairs(recomp))
        theirs = stream_pairs(orig)
        if len(theirs) > ours:
            found.extend(t[2] for t in theirs if t[3])
    return found


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--json', default=os.path.join(os.path.dirname(HERE), os.environ.get('LR2_BUILD', 'build'), 'reccmp.json'))
    ap.add_argument('--min', type=float, default=0.0)
    ap.add_argument('--max', type=float, default=100.0)
    ap.add_argument('--dump', help='print the raw diff structure of this address (format check)')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    data = json.load(open(a.json, encoding='utf-8'))['data']
    rows = []
    for e in data:
        if a.dump and int(e['address'], 16) == int(a.dump, 16):
            print(json.dumps(e.get('diff'))[:1500])
            return
        m = 100.0 * float(e.get('matching', 1))
        if m >= 100.0 or not (a.min <= m <= a.max) or not e.get('diff'):
            continue
        p = pairs(e['diff'])
        if p:
            rows.append((len(p), e['address'], m, e.get('name', ''), p))
    rows.sort(key=lambda r: (-r[0], r[2]))
    for n, ad, m, name, p in rows:
        print('%s %6.2f%% pairs %d  %s  | %s' % (ad, m, n, name[:60], p[0]))
        if a.v:
            for q in p[1:]:
                print('      ' + q)
    print('# %d function(s) with a store + immediate reload of one slot on the original side' % len(rows), file=sys.stderr)


if __name__ == '__main__':
    main()
