#!/usr/bin/env python
"""handback.py - the coordinator's per-worker bookkeeping in one command (notes/ is shared, not committed).

  handback.py done TAG --summary "text"       worker finished: copy its match-only inventory rows, print its proposed
                                              rules (with next free ids), append the DONE line to queue.md, drop TAG
                                              from the pool state
  handback.py rules TAG [--list]              print TAG's proposed rules with the next free id per family (no change)
  handback.py rules TAG --accept Q16,X29      insert TAG's proposed rules (in the order printed by `done`) into the end
                                              of the right family section of matching_rules.md; [--entries 1,3] picks
                                              which proposals (1-based, default: all, in order)
  handback.py next [--tag NAME]               pick the next free tag (HANDOFF "Next free tag") or check NAME, verify
                                              no branch w/TAG and no worktree, run tools/worktree.sh, print the path
  handback.py launch TAG --model M --brief core|full --what "text" [--role matcher|research|tool]
                                              append the LAUNCH line to queue.md, add TAG to notes/pool_state.json,
                                              rewrite HANDOFF's "Next free tag: bNNN (...)"
  handback.py pool                            running tags and free matcher slots
  handback.py --selftest

Global: --dry-run (print what would be written, write nothing), --notes DIR (default: <shared checkout>/notes).
Writes only append, or make one exact replacement that asserts its match count.
"""
import argparse, datetime, json, os, re, subprocess, sys, tempfile, shutil

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def shared_root():
    out = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'], text=True).strip()
    return os.path.dirname(out)


class Ctx:
    def __init__(self, notes, dry):
        self.notes, self.dry = notes, dry

    def p(self, *a):
        return os.path.join(self.notes, *a)

    def read(self, rel):
        with open(self.p(rel), encoding='utf-8', newline='') as f:
            return f.read()

    def write(self, rel, text, what):
        if self.dry:
            print('[dry-run] would write %s: %s' % (rel, what))
            return
        with open(self.p(rel), 'w', encoding='utf-8', newline='') as f:
            f.write(text)
        print('wrote %s: %s' % (rel, what))

    def append(self, rel, lines, what):
        old = self.read(rel)
        if old and not old.endswith('\n'):
            old += '\n'
        self.write(rel, old + ''.join(l.rstrip('\n') + '\n' for l in lines), what)


# ---------------------------------------------------------------- pool state
def load_state(ctx):
    path = ctx.p('pool_state.json')
    if not os.path.exists(path):
        return {'matcher_cap': 3, 'running': {}}
    return json.load(open(path, encoding='utf-8'))


def save_state(ctx, st, what):
    ctx.write('pool_state.json', json.dumps(st, indent=1) + '\n', what)


def pool_summary(st):
    run = st['running']
    by = lambda r: [t for t, v in run.items() if v['role'] == r]
    return by('matcher'), by('research'), by('tool')


def cmd_pool(ctx, a):
    st = load_state(ctx)
    for t, v in st['running'].items():
        print('%-8s %-9s %-7s %s' % (t, v['role'], v.get('model', ''), v.get('what', '')))
    m = pool_summary(st)[0]
    print('matchers %d of %d; free matcher slots: %d' % (len(m), st['matcher_cap'], max(0, st['matcher_cap'] - len(m))))


# ---------------------------------------------------------------- HANDOFF
NEXT_RE = re.compile(r'Next free tag: b(\d+)')


def next_free_number(ctx):
    ms = NEXT_RE.findall(ctx.read('HANDOFF.md'))
    assert len(ms) == 1, 'HANDOFF.md: expected exactly one "Next free tag: bNNN", found %d' % len(ms)
    return int(ms[0])


def rewrite_handoff(ctx, st, next_n):
    text = ctx.read('HANDOFF.md')
    ms = list(re.finditer(r'Next free tag: b\d+[^\n]*', text))
    assert len(ms) == 1, 'HANDOFF.md: expected exactly one "Next free tag" line, found %d' % len(ms)
    m, r, t = pool_summary(st)
    desc = lambda tags: ', '.join('%s %s' % (x, st['running'][x].get('what', '')) for x in tags) or 'none'
    new = 'Next free tag: b%d (MATCHER POOL = %d; matchers: %s; research: %s; tools: %s)' % (
        next_n, st['matcher_cap'], desc(m), desc(r), desc(t))
    ctx.write('HANDOFF.md', text[:ms[0].start()] + new + text[ms[0].end():], 'Next free tag -> b%d' % next_n)


# ---------------------------------------------------------------- queue status
def queue_status(tag):
    f = os.environ.get('HANDBACK_STATUS_FILE')
    if f:
        text = open(f, encoding='utf-8').read()
    else:
        text = subprocess.run(['bash', os.path.join(ROOT, 'tools', 'queue.sh'), 'status'], capture_output=True, text=True,
                              cwd=ROOT).stdout
    hits = re.findall(r'^\s*\S+\s+(\d+)\s+w/%s\s+([0-9a-f]{6,40})\b' % re.escape(tag), text, re.M)
    return hits[-1] if hits else (None, None)


# ---------------------------------------------------------------- worker notes parsing
def section(text, head_re):
    """lines of the first '## ' section whose heading matches head_re (until the next '## ')"""
    lines = text.split('\n')
    out, on = [], False
    for ln in lines:
        if ln.startswith('## '):
            if on:
                break
            on = bool(re.match(head_re, ln, re.I))
            continue
        if on:
            out.append(ln.rstrip('\r'))
    return out if on or out else None


def inventory_rows(worker_text):
    sec = section(worker_text, r'## Match-only (inventory|devices)')
    if not sec:
        return []
    rows = []
    for i, ln in enumerate(sec):
        s = ln.strip()
        if not s.startswith('|'):
            continue
        if re.match(r'^\|[\s:|-]+\|?$', s):
            if rows:
                rows.pop()   # the header row just before the separator
            continue
        rows.append(s)
    return rows


def proposals(worker_text):
    """Entries of the '## Proposed rules' section, each a list of lines.

    Bullet form (current): a rule is a top-level '- ' / '* ' item plus every following line up to the next top-level
    item (indented continuation lines, nested sub-bullets, blank lines inside it, a wrapped line that was not indented).
    Legacy form (no top-level bullets at all): a rule is a non-indented line plus its indented continuation lines.
    Parenthetical notes '(...)' at top level and text before the first rule are not rules."""
    sec = section(worker_text, r'## Proposed rules')
    if not sec:
        return []
    bullet = any(re.match(r'[-*]\s+\S', ln) for ln in sec)
    ents = []
    for ln in sec:
        if bullet:
            starts = re.match(r'[-*]\s+\S', ln) is not None
        else:
            starts = bool(ln.strip()) and ln[0] not in ' 	' and not ln.startswith('(')
        if starts:
            ents.append([ln])
        elif ents:
            ents[-1].append(ln)
    out = []
    for e in ents:
        while e and not e[-1].strip():
            e.pop()
        if bullet:
            e = [re.sub(r'^[-*]\s+', '', e[0], count=1)] + [('  ' + x.lstrip()) if x.strip() and x[0] not in ' 	' else x
                                                          for x in e[1:]]
        out.append(e)
    return out


def bullet_form(worker_text):
    sec = section(worker_text, r'## Proposed rules') or []
    return any(re.match(r'[-*]\s+\S', ln) for ln in sec)


def family_of(text):
    """{family: (heading line index, max id)}"""
    lines = text.split('\n')
    fam = {}
    for i, ln in enumerate(lines):
        m = re.match(r'## ([A-Z]{1,2})\. ', ln)
        if m:
            fam[m.group(1)] = [i, 0]
    for ln in lines:
        m = re.match(r'[-*|]\s*([A-Z]{1,2})(\d+)\b', ln)
        if m and m.group(1) in fam:
            fam[m.group(1)][1] = max(fam[m.group(1)][1], int(m.group(2)))
    # ids are by letter, the sections FL/FS/QS/N/O/P hold other families' ids: keep families that have ids
    return {f: v for f, v in fam.items() if v[1] > 0}


def free_ids(ctx):
    fam = family_of(ctx.read('matching_rules.md'))
    return {f: v[1] + 1 for f, v in fam.items()}


# ---------------------------------------------------------------- done
def cmd_done(ctx, a):
    tag = a.tag
    wp = os.path.join('workers', tag + '.md')
    if not os.path.exists(ctx.p(wp)):
        sys.exit('no notes/%s' % wp)
    wt = ctx.read(wp)
    rows = inventory_rows(wt)
    inv = ctx.read('match_only_inventory.md')
    have = {l.strip() for l in inv.split('\n')}
    new = [r for r in rows if r not in have]
    print('inventory rows: %d in notes, %d new' % (len(rows), len(new)))
    if new:
        ctx.append('match_only_inventory.md', new, '%d inventory rows from %s' % (len(new), tag))
    props = proposals(wt)
    if props:
        nxt = free_ids(ctx)
        print('PROPOSED RULES in %s (accept with: handback.py rules %s --accept ID,ID,...):' % (tag, tag))
        for i, e in enumerate(props, 1):
            print('  [%d] %s' % (i, e[0][:160]))
        print('  next free ids per family: ' + ' '.join('%s%d' % (f, n) for f, n in sorted(nxt.items())))
    qid, sha = queue_status(tag)
    if not qid:
        print('WARNING: no landed/queued entry for w/%s in queue status; using ? for sha and id' % tag)
    st = load_state(ctx)
    date = datetime.date.today().isoformat()
    line = '- DONE %s (%s; w/%s @ %s, q %s): %s' % (tag, date, tag, sha or '?', qid or '?', a.summary)
    ctx.append('queue.md', [line], 'DONE line')
    if tag in st['running']:
        del st['running'][tag]
        save_state(ctx, st, 'removed %s from pool' % tag)
    else:
        print('note: %s was not in pool_state.json' % tag)


# ---------------------------------------------------------------- rules
def guess_family(first, fams):
    """family letter(s) a proposal's first line names (Q-new-1, XE, K2: leading letters; free text: None)"""
    tok = re.match(r'[A-Za-z]+', first.strip())
    if not tok:
        return None
    t = tok.group(0)
    for k in (2, 1):
        if len(t) >= k and t[:k] in fams and (len(t) == k or not t[k:].isalpha() or t[k:] in ('E',)):
            return t[:k]
    return None


def list_rules(ctx, a):
    """--list: every proposed rule with the next free id of its family (a guess from the leading letters; `?` = pick one
    from the family table below), and the accept line to paste"""
    wt = ctx.read(os.path.join('workers', a.tag + '.md'))
    props = proposals(wt)
    if not props:
        print('no proposed rules in notes/workers/%s.md' % a.tag)
        return
    nxt = free_ids(ctx)
    used = dict(nxt)
    ids = []
    for i, e in enumerate(props, 1):
        f = guess_family(e[0], nxt)
        rid = '%s%d' % (f, used[f]) if f else '?'
        if f:
            used[f] += 1
        ids.append(rid)
        print('  [%d] %-5s %s' % (i, rid, e[0][:140]))
    print('next free id per family: ' + ' '.join('%s%d' % (f, n) for f, n in sorted(nxt.items())))
    if '?' not in ids:
        print('accept all: handback.py rules %s --accept %s' % (a.tag, ','.join(ids)))
    else:
        print('rows marked ? have no family letter: choose their ids from the table above and use --entries N,M for a subset')


def cmd_rules(ctx, a):
    if a.list or not a.accept:
        return list_rules(ctx, a)
    wt = ctx.read(os.path.join('workers', a.tag + '.md'))
    props = proposals(wt)
    ids = [x.strip() for x in a.accept.split(',') if x.strip()]
    pick = [int(x) for x in a.entries.split(',')] if a.entries else list(range(1, len(ids) + 1))
    assert len(pick) == len(ids), '--accept has %d ids but %d entries selected' % (len(ids), len(pick))
    assert all(1 <= k <= len(props) for k in pick), 'entry number out of range (1..%d)' % len(props)
    text = ctx.read('matching_rules.md')
    nxt = free_ids(ctx)
    # ids must be the next free ones, in order per family
    for rid in ids:
        m = re.match(r'^([A-Z]{1,2})(\d+)$', rid)
        assert m and m.group(1) in nxt, 'bad rule id %s' % rid
        assert int(m.group(2)) == nxt[m.group(1)], 'id %s is not the next free id (%s%d)' % (rid, m.group(1), nxt[m.group(1)])
        nxt[m.group(1)] += 1
    for rid, k in zip(ids, pick):
        e = props[k - 1]
        # legacy entries start with a provisional label token (Q-new-1, XE); bullet entries were stripped of '- ' already
        first = e[0] if bullet_form(wt) else re.sub(r'^\S+\s*', '', e[0], count=1)
        first = re.sub(r'^\(\s*', '(', first)
        body = [('- %s %s' if first.startswith('(') else '- %s (' + a.tag + ') %s') % (rid, first)] + e[1:]
        fam = re.match(r'[A-Z]+', rid).group(0)
        lines = text.split('\n')
        starts = [i for i, ln in enumerate(lines) if re.match(r'## %s\. ' % fam, ln)]
        assert len(starts) == 1, 'family %s heading count %d' % (fam, len(starts))
        end = len(lines)
        for j in range(starts[0] + 1, len(lines)):
            if lines[j].startswith('## '):
                end = j
                break
        ins = end
        while ins > starts[0] + 1 and not lines[ins - 1].strip():
            ins -= 1
        lines[ins:ins] = body
        text = '\n'.join(lines)
        print('%s <- entry [%d] of %s' % (rid, k, a.tag))
    ctx.write('matching_rules.md', text, 'inserted %s' % ','.join(ids))


# ---------------------------------------------------------------- next / launch
def cmd_next(ctx, a):
    tag = a.tag or 'b%d' % next_free_number(ctx)
    shared = shared_root()
    br = subprocess.run(['git', '-C', shared, 'branch', '--list', 'w/' + tag], capture_output=True, text=True).stdout.strip()
    wt = os.path.join(os.path.dirname(shared), 'lr2-wt', tag)
    wl = subprocess.run(['git', '-C', shared, 'worktree', 'list'], capture_output=True, text=True).stdout
    if br:
        sys.exit('branch w/%s already exists' % tag)
    if os.path.exists(wt) or re.search(r'[\\/]lr2-wt[\\/]%s\s' % re.escape(tag), wl):
        sys.exit('worktree %s already exists' % wt)
    if a.dry_run:
        print('[dry-run] tag %s is free; would run tools/worktree.sh %s -> %s' % (tag, tag, wt))
        return
    out = subprocess.run(['bash', os.path.join(ROOT, 'tools', 'worktree.sh'), tag], capture_output=True, text=True)
    if out.returncode:
        sys.exit(out.stderr)
    print(out.stdout.strip())


def cmd_launch(ctx, a):
    st = load_state(ctx)
    tag = a.tag
    assert tag not in st['running'], '%s already in pool_state.json' % tag
    role = a.role or ('matcher' if re.match(r'^b\d+$', tag) else 'research')
    st['running'][tag] = {'role': role, 'model': a.model, 'what': a.what}
    m = re.match(r'^b(\d+)$', tag)
    nxt = next_free_number(ctx)
    if m:
        nxt = max(nxt, int(m.group(1)) + 1)
    date = datetime.date.today().isoformat()
    ms, rs, ts = pool_summary(st)
    pool = ' '.join(ms) + (' + ' + ' '.join(rs + ts) if rs + ts else '')
    arm = {'core': 'core_brief', 'full': 'FULL brief arm'}[a.brief]
    line = '- LAUNCH %s (%s, %s, %s): %s Pool: %s. Next free tag b%d.' % (tag, date, a.model, arm, a.what.rstrip('.') + '.', pool, nxt)
    if role == 'matcher' and len(ms) > st['matcher_cap']:
        print('WARNING: %d matchers running, cap is %d' % (len(ms), st['matcher_cap']))
    ctx.append('queue.md', [line], 'LAUNCH line')
    save_state(ctx, st, 'added %s (%s)' % (tag, role))
    rewrite_handoff(ctx, st, nxt)


# ---------------------------------------------------------------- selftest
def selftest():
    d = tempfile.mkdtemp(prefix='handback_')
    try:
        n = os.path.join(d, 'notes')
        os.makedirs(os.path.join(n, 'workers'))
        w = lambda rel, t: open(os.path.join(n, rel), 'w', encoding='utf-8', newline='').write(t)
        r = lambda rel: open(os.path.join(n, rel), encoding='utf-8', newline='').read()
        w('queue.md', '- DONE old (x)\n')
        w('HANDOFF.md', '﻿# h\nfoo Next free tag: b190 (old stuff (b1)) tail\nrest\n')
        w('match_only_inventory.md', '## A\n| where | x |\n|---|---|\n| keep | 1 |\n')
        w('matching_rules.md', '## X. Floats\n- X1 a\n- X28 b\n  cont\n\n## Q. Sched\n- Q15 c\n\n## FL. Frame\n- FL3 d\n\n## K. Ctor\n- K1 e\n')
        w('workers/t1.md', '# t1\n## Match-only inventory rows\n| where | device |\n|---|---|\n| keep | 1 |\n| new row | 2 |\n\n'
          '## Proposed rules (c)\nQ-new-1 "alpha" first line\n  more alpha\nXE (t1; 2 x 100%) beta\n  more beta\n\n## Other\nx\n')
        w('pool_state.json', json.dumps({'matcher_cap': 3, 'running': {
            't1': {'role': 'matcher', 'model': 'Opus', 'what': 'w'}, 'b1': {'role': 'matcher', 'model': 'Opus', 'what': 'x'}}}))
        sf = os.path.join(d, 'status.txt')
        w_ = open(sf, 'w'); w_.write('  LANDED     123456 w/t1                       abcdef1 11-21 10:03  | OK\n'); w_.close()
        os.environ['HANDBACK_STATUS_FILE'] = sf
        me = os.path.abspath(__file__)

        def run(*args):
            o = subprocess.run([sys.executable, me, '--notes', n] + list(args), capture_output=True, text=True)
            assert o.returncode == 0, (args, o.stdout, o.stderr)
            return o.stdout
        before = r('queue.md')
        out = run('--dry-run', 'done', 't1', '--summary', 'S')
        assert r('queue.md') == before and 'would write' in out
        out = run('done', 't1', '--summary', 'did it')
        assert 'Q16' in out and 'X29' in out, out
        assert r('match_only_inventory.md').count('| keep | 1 |') == 1 and '| new row | 2 |' in r('match_only_inventory.md')
        assert '- DONE t1 (' in r('queue.md') and '@ abcdef1, q 123456): did it' in r('queue.md')
        assert 't1' not in json.load(open(os.path.join(n, 'pool_state.json')))['running']
        lst = run('rules', 't1', '--list')
        assert 'Q16' in lst and 'X29' in lst and 'next free id per family' in lst, lst
        assert 'Q16' not in r('matching_rules.md'), '--list must not edit'
        run('rules', 't1', '--accept', 'Q16,X29')
        rules = r('matching_rules.md')
        assert rules.index('- Q16 (t1) "alpha"') < rules.index('## FL.') and rules.index('- Q16') > rules.index('- Q15')
        assert rules.index('- X29 (t1; 2 x 100%) beta') < rules.index('## Q.') and rules.index('- X29') > rules.index('cont')
        try:
            run('rules', 't1', '--accept', 'Q16,X29')
            assert False
        except AssertionError as e:
            assert 'not the next free id' in str(e)
        run('launch', 'b190', '--model', 'Opus', '--brief', 'core', '--what', 'try it')
        h = r('HANDOFF.md')
        assert h.startswith('﻿') and 'Next free tag: b191 (MATCHER POOL = 3; matchers: b1 x, b190 try it;' in h and h.count('Next free tag') == 1, h
        assert 'Pool: b1 b190. Next free tag b191.' in r('queue.md')
        assert 'free matcher slots: 1' in run('pool')
        # bullet-form proposals: multi-line rules, nested sub-bullets, a wrapped unindented line, two rules that start alike
        w('workers/t2.md', '# t2\n## Proposed rules\n(note: not a rule)\n'
          '- When a library stalls below exact, try the other back end\n  first (continuation one)\n  - nested point\n\n  second paragraph\n'
          '- When a library stalls below exact, name it from the vtable\nwrapped without indent\n'
          '- Short one\n\n## Other\nx\n')
        pr = proposals(open(os.path.join(n, 'workers/t2.md'), encoding='utf-8').read())
        assert len(pr) == 3, pr
        assert len(pr[0]) == 5 and pr[0][1] == '  first (continuation one)' and pr[0][2] == '  - nested point', pr[0]
        assert pr[1] == ['When a library stalls below exact, name it from the vtable', '  wrapped without indent'], pr[1]
        assert pr[2] == ['Short one'], pr[2]
        run('rules', 't2', '--accept', 'K2,K3', '--entries', '1,2')
        rules = r('matching_rules.md')
        assert '- K2 (t2) When a library stalls below exact, try the other back end\n  first (continuation one)\n' in rules, rules
        assert '- K3 (t2) When a library stalls below exact, name it from the vtable\n  wrapped without indent' in rules, rules
        assert rules.count('(t2) When a library stalls') == 2
        print('selftest OK')
    finally:
        shutil.rmtree(d, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--notes')
    ap.add_argument('--selftest', action='store_true')
    sub = ap.add_subparsers(dest='cmd')
    p = sub.add_parser('done'); p.add_argument('tag'); p.add_argument('--summary', required=True)
    p = sub.add_parser('rules'); p.add_argument('tag'); p.add_argument('--accept'); p.add_argument('--entries')
    p.add_argument('--list', action='store_true', help='print the proposed rules with the next free id per family (no change); also the default without --accept')
    p = sub.add_parser('next'); p.add_argument('--tag')
    p = sub.add_parser('launch'); p.add_argument('tag'); p.add_argument('--model', required=True)
    p.add_argument('--brief', required=True, choices=['core', 'full']); p.add_argument('--what', required=True)
    p.add_argument('--role', choices=['matcher', 'research', 'tool'])
    sub.add_parser('pool')
    for sp in sub.choices.values():
        sp.add_argument('--dry-run', action='store_true', default=argparse.SUPPRESS)
        sp.add_argument('--notes', default=argparse.SUPPRESS)
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.cmd:
        ap.error('command required')
    ctx = Ctx(a.notes or os.path.join(shared_root(), 'notes'), a.dry_run)
    globals()['cmd_' + a.cmd](ctx, a)


if __name__ == '__main__':
    main()
