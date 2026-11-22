#!/usr/bin/env python
"""handback.py - the coordinator's per-worker bookkeeping in one command (notes/ is shared, not committed).

  handback.py done TAG --summary "text"       worker finished: copy its match-only inventory rows, print its proposed
                                              rules (with next free ids), append the DONE line to queue.md, drop TAG
                                              from the pool state
  handback.py finish TAG --summary "text" [--accept IDS | --accept-all | --accept-none]
                                              done + rules in one command, then a short VERIFICATION block: queue entry,
                                              gates with no evidence (MISSING), headline note vs queue, coordinator
                                              actions the note asks for, reverted-but-faithful RE-APPLY candidates
  handback.py start TAG --model M --role R --what "text" [--brief core]
                                              next + launch, then prints the standard worker brief HEADER
                                              (template: tools/brief_header.txt)
  handback.py status                          pool, queue, next free tag / rule ids, current headline in one screen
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
def cmd_next(ctx, a, quiet=False):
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
        return os.path.normpath(wt)
    out = subprocess.run(['bash', os.path.join(ROOT, 'tools', 'worktree.sh'), tag], capture_output=True, text=True)
    if out.returncode:
        sys.exit(out.stderr)
    if quiet:
        print('worktree ready: %s' % os.path.normpath(wt))
    else:
        print(out.stdout.strip())
    return os.path.normpath(wt)


def cmd_launch(ctx, a):
    st = load_state(ctx)
    tag = a.tag
    assert tag not in st['running'], '%s already in pool_state.json' % tag
    role = a.role or ('matcher' if re.match(r'^b\d+$', tag) else 'research')
    st['running'][tag] = {'role': role, 'model': a.model, 'what': a.what,
                          'since': datetime.datetime.now().strftime('%m-%d %H:%M')}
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


# ---------------------------------------------------------------- finish (done + rules + verification)
GATES = [   # (name, regex over note text + queue reason/note)
    ('cmp', r'cmp\.sh|full comparison|full cmp|regressions vs base|at 100%|reccmp'),
    ('equiv', r'equiv(?:\.py)?\b'),
    ('fporder', r'fporder'),
    ('datacheck', r'datacheck'),
    ('rt-unit', r'rt\.sh unit|rt unit|rtunit|rt\.sh run'),
    ('rtgate', r'rtgate'),
    ('precheck', r'precheck'),
]


def landq_dir(ctx):
    return os.environ.get('LR2_LANDQ') or os.path.join(ctx.notes, 'landq')


def queue_entries(ctx):
    d = os.path.join(landq_dir(ctx), 'e')
    out = []
    if os.path.isdir(d):
        for n in os.listdir(d):
            if n.endswith('.json'):
                try:
                    out.append(json.load(open(os.path.join(d, n), encoding='utf-8')))
                except ValueError:
                    pass
    return sorted(out, key=lambda e: e.get('seq', 0))


def queue_entry(ctx, tag):
    es = [e for e in queue_entries(ctx) if e.get('branch') == 'w/' + tag]
    return es[-1] if es else None


def touches_src(entry):
    """True / False / None (unknown): does the landed change touch src/?"""
    if os.environ.get('HANDBACK_SRC_CHANGED') in ('0', '1'):      # selftest override
        return os.environ['HANDBACK_SRC_CHANGED'] == '1'
    try:
        head = entry.get('landed_head') or entry['commit']
        out = subprocess.run(['git', '-C', shared_root(), 'diff', '--name-only', entry['orig'], head, '--', 'src'],
                             capture_output=True, text=True)
        return bool(out.stdout.strip()) if out.returncode == 0 else None
    except Exception:
        return None


def claimed_headline(text):
    """(old, new) from the worker's note: 'headline 4966 -> 4967' / 'HEADLINE 4963->4964'; None when absent"""
    ms = re.findall(r'headline\D{0,12}(\d{3,5})\s*(?:->|→|to)\s*(\d{3,5})', text, re.I)
    return (int(ms[-1][0]), int(ms[-1][1])) if ms else None


def queue_counts(reason):
    m = re.search(r'(\d+) dropped from 100% \((\d+) -> (\d+) at 100%, \+(\d+) new\)', reason or '')
    return tuple(int(x) for x in m.groups()) if m else None


def role_of(ctx, tag):
    """matcher / research / tool: pool_state role if the tag is still listed, else a b<N> tag is a matcher, else a
    tag with a LAUNCH line in queue.md is a non-matcher (research); None when unknown"""
    r = load_state(ctx)['running'].get(tag, {}).get('role')
    if r:
        return r
    if re.match(r'^b\d+$', tag):
        return 'matcher'
    if re.search(r'^- LAUNCH %s \(' % re.escape(tag), ctx.read('queue.md'), re.M):
        return 'research'
    return None


def verification(ctx, tag, wt):
    """compact VERIFICATION lines (a list of str) for the coordinator"""
    L = []
    e = queue_entry(ctx, tag)
    if not e:
        L.append('queue: NO ENTRY for w/%s (never submitted? or LR2_LANDQ differs)' % tag)
    else:
        L.append('queue %s %s w/%s @ %s -> %s | %s' % (e['id'][-6:], e['status'], tag, e['commit'][:7],
                 (e.get('landed_head') or '-')[:7], (e.get('reason') or '')[:150]))
    blob = wt + '\n' + (e.get('reason', '') + '\n' + e.get('note', '') if e else '')
    src = touches_src(e) if e else None
    role = role_of(ctx, tag)
    if src is False:
        L.append('gates: tools/notes-only landing (no src/ change): fp/rt/data gates n/a')
    elif role in ('research', 'tool') and src is not True:
        L.append('gates: n/a (role %s, no src/ change recorded): %s' % (role, ' '.join('%s=n/a' % n for n, _ in GATES)))
    else:
        miss = [n for n, rx in GATES if not (re.search(rx, blob, re.I) or (n == 'precheck' and e and e['status'] == 'LANDED'))]
        L.append('gates%s: %s' % (' (src change unknown)' if src is None else '',
                                  ' '.join('%s=%s' % (n, 'MISSING' if n in miss else 'ok') for n, _ in GATES)))
        if miss:
            L.append('  MISSING no evidence of: %s -> resume the worker (SendMessage) to run them' % ', '.join(miss))
    claim = claimed_headline(wt)
    qc = queue_counts(e.get('reason') if e else '')
    if claim and qc:
        d_note, d_q = claim[1] - claim[0], (qc[2] - qc[1])
        L.append('headline: note %d -> %d (%+d); queue %d -> %d at 100%% (%+d, %d dropped)%s' % (
            claim[0], claim[1], d_note, qc[1], qc[2], d_q, qc[0], '' if d_note == d_q else '  ** DISAGREE **'))
    elif claim:
        L.append('headline: note %d -> %d (%+d); queue recorded no counts (no regression line in the landing)' % (
            claim[0], claim[1], claim[1] - claim[0]))
    else:
        L.append('headline: none claimed in the note' + ('; queue %d -> %d at 100%% (%d dropped)' % (qc[1], qc[2], qc[0]) if qc else ''))
    lines = wt.split('\n')
    asks = [l.strip() for l in lines if re.search(r'coordinator[ -](please |action|to |must )?(apply|needed)', l, re.I)]
    asks += [l.strip() for l in (section(wt, r'## Coordinator action') or []) if l.strip()]
    seen = set()
    asks = [l for l in asks if not (l in seen or seen.add(l))]
    if asks:
        L.append('COORDINATOR ACTION asked by the note (verbatim):')
        L += ['  ' + l[:200] for l in asks[:8]]
        if len(asks) > 8:
            L.append('  ... %d more in notes/workers/%s.md' % (len(asks) - 8, tag))
    rev = [l.strip() for l in lines if re.search(r'revert', l, re.I)
           and re.search(r'faithful|(?<!in)correct\b|reproduces the original', l, re.I)
           and not re.search(r'unfaithful|not faithful|incorrect|not correct', l, re.I)]
    for l in rev[:6]:
        L.append('RE-APPLY? ' + l[:170])
    if len(rev) > 6:
        L.append('RE-APPLY? ... %d more in the note' % (len(rev) - 6))
    return L


def cmd_finish(ctx, a):
    import contextlib, io
    tag = a.tag
    wp = os.path.join('workers', tag + '.md')
    if not os.path.exists(ctx.p(wp)):
        sys.exit('no notes/%s' % wp)
    wt = ctx.read(wp)
    props = proposals(wt)
    accept = None
    nxt = free_ids(ctx)
    used, guess = dict(nxt), []
    for e in props:
        f = guess_family(e[0], nxt)
        guess.append('%s%d' % (f, used[f]) if f else '?')
        if f:
            used[f] += 1
    if a.accept_all:
        if '?' in guess:
            sys.exit('--accept-all: a proposal has no family letter; use --accept with explicit ids (nothing written)')
        accept = ','.join(guess)
    elif a.accept:
        accept = a.accept
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        cmd_done(ctx, a)
        if accept:
            cmd_rules(ctx, argparse.Namespace(tag=tag, list=False, accept=accept, entries=None))
    print('\n'.join(l for l in buf.getvalue().split('\n') if re.match(
        r'(inventory rows|WARNING|note:|\[dry-run\]|[A-Z]{1,2}\d+ <- entry)', l)))
    if props and not accept and not a.accept_none:
        print('PROPOSED RULES (%d) NOT accepted; rerun with --accept IDS / --accept-all / --accept-none:' % len(props))
        for i, e in enumerate(props, 1):
            print('  [%d] %-5s %s' % (i, guess[i - 1], e[0][:130]))
        if '?' not in guess:
            print('  --accept %s' % ','.join(guess))
    elif props and accept:
        print('rules accepted: %s' % accept)
    elif props:
        print('rules: %d proposed, none accepted (--accept-none)' % len(props))
    print('--- VERIFICATION %s ---' % tag)
    print('\n'.join(verification(ctx, tag, wt)))


# ---------------------------------------------------------------- start (next + launch + brief header)
ROLE_REPORT = {'matcher': '<= 12 lines', 'research': '<= 10 lines', 'tool': '<= 10 lines, one line per item'}


def brief_header(ctx, tag, role, model, what, wtpath, brief='core'):
    text = open(os.path.join(HERE, 'brief_header.txt'), encoding='utf-8').read()
    secs, cur = {}, None
    for ln in text.split('\n'):
        if ln.startswith('#'):
            continue
        m = re.match(r'=== (\w+)\s*$', ln)
        if m:
            cur = m.group(1)
            secs[cur] = []
        elif cur:
            secs[cur].append(ln)
    body = '\n'.join(secs['common']).rstrip('\n') + '\n' + '\n'.join(secs.get(role, [])).rstrip('\n')
    sub = {'tag': tag, 'path': wtpath, 'branch': 'w/' + tag, 'role': role, 'model': model, 'what': what,
           'notes': os.path.normpath(os.path.join(ctx.notes, 'workers', tag + '.md')), 'shared': os.path.normpath(shared_root()),
           'report': ROLE_REPORT.get(role, '<= 10 lines'),
           'submit': 'tools/queue.sh submit w/%s --note "one line: units, scores, caveats"' % tag,
           'core': os.path.normpath(os.path.join(ctx.notes, 'core_brief.md' if brief == 'core' else 'worktree_brief.md'))}
    for k, v in sub.items():
        body = body.replace('{%s}' % k, v)
    return body


def cmd_start(ctx, a):
    role = a.role or ('matcher' if re.match(r'^b\d+$', a.tag) else 'research')
    wtpath = cmd_next(ctx, argparse.Namespace(tag=a.tag, dry_run=a.dry_run), quiet=True)
    cmd_launch(ctx, argparse.Namespace(tag=a.tag, model=a.model, brief=a.brief, what=a.what, role=role))
    print('=== BRIEF HEADER (paste, then append the task details) ===')
    print(brief_header(ctx, a.tag, role, a.model, a.what, wtpath, a.brief))


# ---------------------------------------------------------------- status
def cmd_status(ctx, a):
    st = load_state(ctx)
    print('POOL (matchers %d of %d):' % (len(pool_summary(st)[0]), st['matcher_cap']))
    for t, v in st['running'].items():
        print('  %-8s %-8s %-7s since %-16s %s' % (t, v['role'], v.get('model', ''), v.get('since', '?'), v.get('what', '')[:70]))
    if not st['running']:
        print('  (none running)')
    es = queue_entries(ctx)
    cnt = lambda s: sum(1 for e in es if e['status'] == s)
    f = os.environ.get('HANDBACK_STATUS_FILE')
    if f:
        head = open(f, encoding='utf-8').read().split('\n')[0]
    else:
        out = subprocess.run(['bash', os.path.join(ROOT, 'tools', 'queue.sh'), 'status'], capture_output=True, text=True, cwd=ROOT).stdout
        head = out.split('\n')[0]
    print('QUEUE: %d pending, %d running, %d failed | %s' % (cnt('PENDING'), cnt('RUNNING'), cnt('FAILED'), head[:110]))
    for e in [e for e in es if e['status'] in ('PENDING', 'RUNNING')]:
        print('  %-8s %s %s' % (e['status'], e['branch'], e['commit'][:7]))
    for e in [e for e in es if e['status'] == 'LANDED'][-5:]:
        print('  landed %s %-18s %s %s' % (e['id'][-6:], e['branch'], (e.get('finished') or e['time'])[5:16], (e.get('reason') or '')[:70]))
    ids = free_ids(ctx)
    print('NEXT free tag b%d; next free rule ids: %s' % (next_free_number(ctx), ' '.join('%s%d' % kv for kv in sorted(ids.items()))))
    hl = re.findall(r'headline\D{0,12}(\d{3,5})(?:\s*(?:->|→|to)\s*(\d{3,5}))?', ctx.read('queue.md'), re.I)
    # live counts.py on the last landing's notes/reccmp.json (+ its reccmp_thunks.txt), the same code path as
    # `python tools/counts.py notes/reccmp.json` (tools19: the old cached headline_cache.txt line counted 0 thunks)
    live = None
    rj = ctx.p('reccmp.json')
    if os.path.exists(rj):
        try:
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import counts
            m = re.search(r'HEADLINE[^:]*:\s*(\d+) of (\d+) \(incl\. (\d+)', counts.lines(rj)[0])
            live = m.groups() if m else None
        except Exception as ex:     # status never fails on the headline
            print('HEADLINE: counts.py on notes/reccmp.json failed: %s' % ex)
    qc = [queue_counts(e.get('reason')) for e in es if e['status'] == 'LANDED' and queue_counts(e.get('reason'))]
    if live:
        print('HEADLINE: %s of %s (counts.py on notes/reccmp.json, incl. %s atexit thunks)%s' % (live[0], live[1], live[2],
              '; last regression-gated landing %d at 100%%' % qc[-1][2] if qc else ''))
        return
    print('HEADLINE: %s%s' % (('%s (last DONE line in queue.md)' % (hl[-1][1] or hl[-1][0])) if hl else 'n/a',
                              '; last regression-gated landing %d at 100%%' % qc[-1][2] if qc else ''))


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
        # finish / status / start
        os.makedirs(os.path.join(n, 'landq', 'e'))
        ent = lambda i, br, st, reason, note='': open(os.path.join(n, 'landq', 'e', '%d.json' % i), 'w').write(json.dumps({
            'id': '17000000000%d' % i, 'seq': i, 'branch': br, 'commit': 'c' * 40, 'orig': 'd' * 40, 'time': '2026-11-22 07:00:00',
            'status': st, 'reason': reason, 'note': note, 'landed_head': 'e' * 40}))
        ent(900001, 'w/t3', 'LANDED', 'OK regressions vs base abc: 0 dropped from 100% (4841 -> 4843 at 100%, +2 new)  [ordercheck 0 WARN]', 'n')
        ent(900002, 'w/old', 'LANDED', 'OK uiv  no changed function below 100%')
        w('workers/t3.md', '# t3\n## Coordinator action needed\nadd inventory row for 0x401234 (coordinator please apply)\n\n'
          '## Final / gates\ncmp.sh full comparison, equiv on 3 functions, datacheck 0, precheck --quick. HEADLINE 4963->4964.\n\n'
          '## Rows\nFN 0x477170 92.81->70.50 x87: SetSize reproduces the original exactly (faithful) but scratch regs drop; reverted.\n'
          'FN 0x4dd460 94->92 bitfield: tried an unfaithful shape; reverted.\n\n## Proposed rules\n- Q-new-9 "gamma" rule\n  more\n')
        os.environ['HANDBACK_SRC_CHANGED'] = '1'
        out = run('finish', 't3', '--summary', 'S3', '--accept-none')
        for needle in ('fporder=MISSING', 'rtgate=MISSING', 'rt-unit=MISSING', 'equiv=ok', 'datacheck=ok', 'precheck=ok',
                       'DISAGREE', 'coordinator please apply', 'RE-APPLY? FN 0x477170'):
            assert needle in out, (needle, out)
        assert 'RE-APPLY? FN 0x4dd460' not in out, out
        assert '4841 -> 4843' in out and len(out.split('\n')) < 40, out
        assert '- DONE t3 (' in r('queue.md')
        os.environ['HANDBACK_SRC_CHANGED'] = '0'
        out = run('--dry-run', 'finish', 't3', '--summary', 'S3', '--accept-all')
        assert 'n/a' in out and 'fporder=MISSING' not in out and 'Q17 <- entry' in out, out
        del os.environ['HANDBACK_SRC_CHANGED']
        # role research / tool, src change unknown (no git data for the fake entry): gates print n/a, not MISSING
        ent(900003, 'w/res1', 'LANDED', 'OK notes only')
        w('workers/res1.md', '# res1\nresearch note\n')
        w('queue.md', r('queue.md') + '- LAUNCH res1 (2026-11-22, Sonnet, core_brief): research. Pool: res1. Next free tag b191.\n')
        out = run('finish', 'res1', '--summary', 'S', '--accept-none')
        assert 'gates: n/a (role research' in out and 'MISSING' not in out, out
        out = run('status')     # no reccmp.json in the fake notes: falls back to the queue.md DONE line
        assert 'POOL' in out and 'QUEUE: 0 pending' in out and 'landed' in out and 'NEXT free tag b191' in out and 'HEADLINE' in out, out
        out = run('--dry-run', 'start', 'zz9', '--model', 'Sonnet', '--role', 'matcher', '--what', 'try zz9')
        assert 'CORRECT-OVER-PERCENT' in out and 'source tools/env.sh' in out and 'w/zz9' in out and 'python -' in out, out
        assert 'CORRECT-OVER-PERCENT' not in run('--dry-run', 'start', 'zz9', '--model', 'Sonnet', '--role', 'tool', '--what', 'x')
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
    p = sub.add_parser('finish'); p.add_argument('tag'); p.add_argument('--summary', required=True)
    g = p.add_mutually_exclusive_group()
    g.add_argument('--accept', help='rule ids for the proposals in order, e.g. Q16,X29')
    g.add_argument('--accept-all', action='store_true', help='accept every proposal under the next free id of its guessed family')
    g.add_argument('--accept-none', action='store_true')
    p = sub.add_parser('start'); p.add_argument('tag'); p.add_argument('--model', required=True)
    p.add_argument('--role', choices=['matcher', 'research', 'tool']); p.add_argument('--what', required=True)
    p.add_argument('--brief', default='core', choices=['core', 'full'])
    sub.add_parser('status')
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
