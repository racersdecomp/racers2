"""Token/waste review for this project's Claude Code transcripts (coordinator process pass).
Per subagent: turns, context size per turn, output, cache reads, polling tool calls (sleep/tail/status/ledger).
Usage: python tools/tokenstats.py   (reads ~/.claude/projects/<project-dir-name>)."""
import json, glob, os, re, collections, sys
root = os.path.join(os.path.expanduser('~/.claude/projects'), os.environ.get('LR2_CLAUDE_PROJECT') or re.sub(r'[^A-Za-z0-9]', '-', __import__('lr2paths').SHARED))
rows = []
for f in glob.glob(root + '/*/subagents/*.jsonl'):
    best = {}
    first_ctx = None
    model = '?'
    desc = ''
    tools = collections.Counter()
    poll = 0
    sleep_s = 0
    bigreads = 0
    for line in open(f, encoding='utf-8', errors='replace'):
        try: d = json.loads(line)
        except Exception: continue
        m = d.get('message') if isinstance(d, dict) else None
        if not isinstance(m, dict): continue
        if m.get('role') == 'user' and not desc:
            c = m.get('content')
            if isinstance(c, str): desc = c[:60].replace('\n', ' ')
            elif isinstance(c, list):
                for b in c:
                    if isinstance(b, dict) and b.get('type') == 'text':
                        desc = b['text'][:60].replace('\n', ' '); break
        if 'usage' in m and m.get('id'):
            u = m['usage']; model = m.get('model', model)
            tot_in = (u.get('input_tokens') or 0) + (u.get('cache_read_input_tokens') or 0) + (u.get('cache_creation_input_tokens') or 0)
            if first_ctx is None: first_ctx = tot_in
            prev = best.get(m['id'])
            rec = (tot_in, u.get('output_tokens') or 0, u.get('cache_read_input_tokens') or 0)
            if not prev or rec[1] > prev[1]: best[m['id']] = rec
        if m.get('role') == 'assistant':
            for b in m.get('content') or []:
                if isinstance(b, dict) and b.get('type') == 'tool_use':
                    tools[b.get('name')] += 1
                    cmd = json.dumps(b.get('input', {}))
                    if re.search(r'queue\.sh status|tail -[0-9]|sleep |Monitor|ledger\.md|grep .*LANDED', cmd): poll += 1
                    for s in re.findall(r'sleep (\d+)', cmd): sleep_s += int(s)
    turns = len(best)
    if not turns: continue
    ctx = [r[0] for r in best.values()]
    rows.append(dict(f=os.path.basename(f)[:20], desc=desc, model=model.replace('claude-', ''), turns=turns,
                     first=first_ctx, avgctx=sum(ctx) // turns, maxctx=max(ctx), out=sum(r[1] for r in best.values()),
                     cr=sum(r[2] for r in best.values()), poll=poll, sleep=sleep_s, tools=sum(tools.values())))
rows.sort(key=lambda r: -r['cr'])
tot = sum(r['cr'] for r in rows)
print('agents', len(rows), 'total cache_read', tot)
for k in ('first', 'avgctx', 'turns', 'poll'):
    vals = sorted(r[k] for r in rows)
    print(k, 'median', vals[len(vals)//2], 'p90', vals[int(len(vals)*0.9)])
print('poll calls total', sum(r['poll'] for r in rows), 'of tool calls', sum(r['tools'] for r in rows))
print('top 15 by cache read:')
for r in rows[:15]:
    print(f"{r['model']:12} turns {r['turns']:4} first {r['first']//1000:4}K avg {r['avgctx']//1000:4}K max {r['maxctx']//1000:4}K poll {r['poll']:3} sleep {r['sleep']:5}s cr {r['cr']/1e6:6.1f}M  {r['desc']}")
