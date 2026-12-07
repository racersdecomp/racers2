"""headless.py - run pool workers as full headless Claude sessions (`claude -p`) instead of Agent-tool subagents.

Why: Agent subagents only write 5-minute prompt cache, so every build/queue wait > 5 min re-writes the whole context;
headless sessions write 1-hour cache (measured 2026-11-28, notes/queue.md).

  headless.py newtag PREFIX [--note T]        reserve and print the next free tag for PREFIX (e.g. dfx -> dfx7)
  headless.py launch TAG --model opus|sonnet|fable|neon|neon-x|neon-m --prompt-file F [--cwd DIR]   (neon* = Gemini via the agy CLI)
        start a detached worker; session id, pid and log path go to notes/headless/TAG.json; log = TAG.jsonl
  headless.py resume TAG --prompt-file F      continue the same session (same cache) with a new message
  headless.py wait TAG                        block until the worker exits, then print its status (run in background
                                              from the coordinator so the harness wakes you when it ends)
  headless.py status [TAG]                    alive?, turns, context size, tokens, last activity, last text
  headless.py result TAG                      the worker's final report (the hand-back text)
  headless.py stop TAG                        kill the worker
"""
import argparse, json, os, re, subprocess, sys, time, uuid
from datetime import datetime, timedelta, timezone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lr2paths, tagdb
ROOT = lr2paths.SHARED
STATE = os.path.join(ROOT, "notes", "headless")
MODELS = {"opus": "claude-opus-5-5", "sonnet": "claude-sonnet-5-5", "fable": "claude-fable-5-2", "haiku": "claude-haiku-5-5",
          "neon": "gemini-4-neon-high", "neon-x": "gemini-4-neon-xhigh", "neon-m": "gemini-4-neon-medium",
          "agy-opus": "agy:claude-opus-5-5-high",
          "qwen": "pi:qwenlocal/Qwen3.6-35B-A3B-Q4_K_M"}
# pi workers: "pi:<provider>/<model>" runs the pi coding agent (npm @earendil-works/pi-coding-agent) with a provider from
# ~/.pi/agent/models.json (API keys live only there). qwenlocal = the user's local llama.cpp Qwen (32K context per slot, 2 slots).
NODE = os.path.join(os.environ.get("ProgramFiles", r"C:\Program Files"), "nodejs", "node.exe")
PI_CLI = os.path.join(os.environ.get("APPDATA", ""), "npm", "node_modules", "@earendil-works", "pi-coding-agent", "dist",
                      "bundle", "cli.js")
# Quota fallback chain: when an agy run ends without status SUCCESS (agy prints no documented quota error, so any failed run
# counts), the model is marked exhausted for EXHAUST_MIN minutes and the worker is relaunched on the next model in the same
# worktree with a continue note. Opus through agy has its own Antigravity limit; the last step is our own claude plan.
FALLBACK = {"gemini-4-neon-high": "agy:claude-opus-5-5-high", "gemini-4-neon-xhigh": "agy:claude-opus-5-5-high",
            "gemini-4-neon-medium": "agy:claude-opus-5-5-high", "agy:claude-opus-5-5-high": "claude-opus-5-5"}
EXHAUST_MIN = 60
# Gemini models run through the official, unmodified Antigravity CLI (`agy`) in headless print mode, which the Antigravity
# Additional Terms (clause 6, Dec 2026) list as a supported interface ("using the Antigravity CLI in headless mode", "calling it
# as a tool or subagent from another harness"). Never read, copy or reuse agy's OAuth credentials, never use it as a raw model
# proxy (it always runs its own agent loop on a whole task), and never share one sign-in across users.


def is_pi(model):
    return model.startswith("pi:")


def is_agy(model):
    return model.startswith("gemini") or model.startswith("agy:")


def agy_model(model):
    return model[4:] if model.startswith("agy:") else model


def exhausted():
    f = os.path.join(STATE, "agy_exhausted.json")
    try:
        d = json.load(open(f, encoding="utf-8"))
    except (OSError, ValueError):
        return {}
    now = datetime.now()
    return {m: t for m, t in d.items() if datetime.fromisoformat(t) > now}  # value = when the quota resets


def reset_after(err):
    """agy quota errors end 'Resets in 3h40m10s.': return that as a timedelta, or None."""
    m = re.search(r"Resets in\s*(?:(\d+)h)?\s*(?:(\d+)m)?\s*(?:(\d+)s)?", err or "")
    if not m or not any(m.groups()):
        return None
    h_, m_, s_ = (int(x or 0) for x in m.groups())
    return timedelta(hours=h_, minutes=m_, seconds=s_ + 60)


def mark_exhausted(model, err=None):
    d = exhausted()
    d[model] = (datetime.now() + (reset_after(err) or timedelta(minutes=EXHAUST_MIN))).isoformat(timespec="seconds")
    json.dump(d, open(os.path.join(STATE, "agy_exhausted.json"), "w", encoding="utf-8"), indent=1)


def pick_model(model):
    """First model of the fallback chain starting at `model` that is not marked exhausted."""
    ex = exhausted()
    while model in ex and model in FALLBACK:
        model = FALLBACK[model]
    return model


def path(tag, ext):
    return os.path.join(STATE, f"{tag}.{ext}")


def load(tag):
    with open(path(tag, "json"), encoding="utf-8") as f:
        return json.load(f)


def save(tag, st):
    with open(path(tag, "json"), "w", encoding="utf-8") as f:
        json.dump(st, f, indent=1)


def recent_same_prompt(tag, prompt_file, hours=6):
    """Legacy (pre-tagdb) tags: a relaunch within `hours` of the last run, with the same prompt file, is a restart."""
    if not os.path.exists(path(tag, "json")):
        return False
    runs = load(tag).get("runs") or []
    if not runs:
        return False
    try:
        last = datetime.fromisoformat(runs[-1]["at"][:19])
    except (KeyError, ValueError):
        return False
    same = os.path.normcase(os.path.abspath(runs[-1].get("prompt", ""))) == os.path.normcase(os.path.abspath(prompt_file))
    return same and datetime.now() - last < timedelta(hours=hours)


def alive(pid):
    out = subprocess.run(["tasklist", "/FI", f"PID eq {pid}", "/NH"], capture_output=True, text=True).stdout
    return str(pid) in out


def start(tag, st, prompt_file, resume):
    os.makedirs(STATE, exist_ok=True)
    if is_pi(st["model"]):
        prov, _, mdl = st["model"][3:].partition("/")
        verb = "Continue: read" if resume else "Read"
        msg = (f"{verb} the file {os.path.abspath(prompt_file)} in full and carry out the task it describes, working "
               "autonomously until it is done. Your final reply is your hand-back report.")
        sdir = os.path.join(STATE, "pi-sessions")
        os.makedirs(sdir, exist_ok=True)
        cmd = [NODE, PI_CLI, "--provider", prov, "--model", mdl, "--mode", "json", "--session-dir", sdir]
        cmd += (["--session", st["session"]] if resume else ["--session-id", st["session"]]) + [msg]
        stdin = subprocess.DEVNULL
    elif is_agy(st["model"]):
        msg = (f"Read the file {os.path.abspath(prompt_file)} in full and carry out the task it describes, working "
               "autonomously until it is done. Your final reply is your hand-back report.")
        if resume:
            msg = (f"Continue: read the file {os.path.abspath(prompt_file)} in full and carry out what it asks. "
                   "Your final reply is your hand-back report.")
        cmd = ["agy", "--model", agy_model(st["model"]), "--output-format", "stream-json", "--dangerously-skip-permissions"]
        if resume and st.get("conversation"):
            cmd += ["--conversation", st["conversation"]]
        cmd += ["-p", msg]
        stdin = subprocess.DEVNULL
    else:
        cmd = ["claude", "-p", "--model", st["model"], "--dangerously-skip-permissions",
               "--output-format", "stream-json", "--verbose", "--name", tag]
        cmd += ["--resume", st["session"]] if resume else ["--session-id", st["session"]]
        stdin = open(prompt_file, "rb")
    log = open(path(tag, "jsonl"), "a", encoding="utf-8")
    # NEW_PROCESS_GROUP | CREATE_NO_WINDOW: the worker gets a hidden console that its shell children inherit.
    # DETACHED_PROCESS (no console at all) made every child powershell open its own Windows Terminal window,
    # which stayed on the desktop as a launch-error tab (agy/Neon workers, 2026-12-06).
    flags = 0x00000200 | 0x08000000
    p = subprocess.Popen(cmd, stdin=stdin, stdout=log, stderr=subprocess.STDOUT,
                         cwd=st["cwd"], creationflags=flags, shell=False)
    st["pid"] = p.pid
    st.setdefault("runs", []).append({"at": datetime.now().isoformat(timespec="seconds"), "prompt": prompt_file,
                                      "resume": resume})
    save(tag, st)
    print(f"{tag}: pid {p.pid} session {st['session']} model {st['model']} cwd {st['cwd']}")


def scan(tag):
    """Summarise the stream-json log."""
    s = {"turns": 0, "ctx": 0, "cache_read": 0, "w5m": 0, "w1h": 0, "out": 0, "last": "", "text": "", "result": None,
         "cost": 0.0}
    p = path(tag, "jsonl")
    if not os.path.exists(p):
        return s
    for line in open(p, encoding="utf-8", errors="replace"):
        try:
            d = json.loads(line)
        except ValueError:
            continue
        t = d.get("type")
        if t in ("message_end", "agent_end", "agent_settled", "session") and ("message" in d or t != "message_end"):
            if t == "message_end" and (d.get("message") or {}).get("role") == "assistant":  # pi
                m = d["message"]
                u = m.get("usage") or {}
                s["turns"] += 1
                s["ctx"] = u.get("input", 0) + u.get("cacheRead", 0)
                s["cache_read"] += u.get("cacheRead", 0)
                s["out"] += u.get("output", 0)
                txt = "".join(c.get("text", "") for c in m.get("content", []) if c.get("type") == "text").strip()
                if txt:
                    s["text"] = txt
                s["status"] = m.get("stopReason")
                continue
            if t == "agent_end":
                s["result"] = s["text"] or "(pi agent ended with no text)"
                continue
            if t in ("agent_settled", "session"):
                continue
        ev = d.get("event")
        if ev:  # agy stream-json
            if ev == "init":
                s["conversation"] = d.get("conversation_id")
            elif ev == "step_update":
                su = d.get("step_update", {})
                if su.get("step_type") == "agent_response":
                    if su.get("state") == "ACTIVE" and su.get("text_delta") is not None:
                        s.setdefault("_cur", []).append(su["text_delta"])
                    elif su.get("state") == "DONE":
                        cur = "".join(s.pop("_cur", [])) + (su.get("text_delta") or "")
                        if cur.strip():
                            s["text"] = cur.strip()
                        u = su.get("usage") or {}
                        s["turns"] += 1
                        s["ctx"] = u.get("input_tokens", 0) + u.get("cache_read_tokens", 0)
                        s["cache_read"] += u.get("cache_read_tokens", 0)
                        s["out"] += u.get("output_tokens", 0)
            elif ev == "result":
                r = d.get("result", {})
                s["result"] = r.get("response") or r.get("status")
                s["status"] = r.get("status")
                s["error"] = r.get("error")
            continue
        if t == "assistant":
            m = d.get("message", {})
            u = m.get("usage") or {}
            s["turns"] += 1
            s["ctx"] = u.get("input_tokens", 0) + u.get("cache_read_input_tokens", 0) + u.get("cache_creation_input_tokens", 0)
            s["cache_read"] += u.get("cache_read_input_tokens", 0)
            cc = u.get("cache_creation") or {}
            s["w5m"] += cc.get("ephemeral_5m_input_tokens", 0)
            s["w1h"] += cc.get("ephemeral_1h_input_tokens", 0)
            s["out"] += u.get("output_tokens", 0)
            for c in m.get("content", []):
                if c.get("type") == "text" and c.get("text", "").strip():
                    s["text"] = c["text"].strip()
        elif t == "result":
            s["result"] = d.get("result") or d.get("subtype")
            s["cost"] += d.get("total_cost_usd") or 0
    s["last"] = datetime.fromtimestamp(os.path.getmtime(p)).strftime("%m-%d %H:%M")
    return s


def show(tag):
    st = load(tag)
    s = scan(tag)
    if s.get("conversation") and not st.get("conversation"):
        st["conversation"] = s["conversation"]; save(tag, st)
    a = "RUNNING" if st.get("pid") and alive(st["pid"]) else "exited"
    print(f"{tag:8} {a:7} {st['model'][7:]:10} turns {s['turns']:4} ctx {s['ctx']//1000:4}K  read {s['cache_read']/1e6:6.1f}M"
          f"  w1h {s['w1h']/1e6:5.1f}M w5m {s['w5m']/1e6:4.1f}M  last {s['last']}")
    if a == "exited" and s["result"]:
        print("   result:", str(s["result"])[:300].replace("\n", " "))
    elif s["text"]:
        print("   last text:", s["text"][:200].replace("\n", " "))


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    ap =argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    l = sub.add_parser("launch"); l.add_argument("tag"); l.add_argument("--model", required=True)
    l.add_argument("--prompt-file", required=True); l.add_argument("--cwd")
    l.add_argument("--reuse", action="store_true", help="launch a tag that was used before (continue an old unit on purpose)")
    nt = sub.add_parser("newtag", help="allocate the next free tag for a prefix (tools/tagdb.py)")
    nt.add_argument("prefix"); nt.add_argument("--note")
    r = sub.add_parser("resume"); r.add_argument("tag"); r.add_argument("--prompt-file", required=True)
    for n in ("wait", "result", "stop"):
        sub.add_parser(n).add_argument("tag")
    sub.add_parser("status").add_argument("tag", nargs="?")
    sv = sub.add_parser("supervise"); sv.add_argument("--max", type=int, default=6)
    sv.add_argument("--todo", default=os.path.join(STATE, "todo")); sv.add_argument("--stop-after", type=int, default=3)
    sv.add_argument("--adopt", nargs="*", help="already-running tags to watch"); sv.add_argument("--done-before", nargs="*")
    a = ap.parse_args()

    if a.cmd == "newtag":
        print(tagdb.new_tag(a.prefix, a.note))
        return
    if a.cmd == "launch":
        if os.path.exists(path(a.tag, "json")):
            st = load(a.tag)
            if st.get("pid") and alive(st["pid"]):
                sys.exit(f"{a.tag} already running (pid {st['pid']})")
        # Tag allocation lives in tools/tagdb.py (notes/headless/tags.db): get tags with `headless.py newtag PREFIX`.
        # A tag used before is refused unless this is a relaunch of the same prompt (qqueue) or --reuse is given.
        refusal = tagdb.check_launch(a.tag, a.prompt_file, a.reuse, recent_same_prompt(a.tag, a.prompt_file))
        if refusal:
            sys.exit(refusal)
        cwd = a.cwd or os.path.join(lr2paths.WT_ROOT, a.tag)
        if not os.path.isdir(cwd):
            cwd = ROOT
        st = {"tag": a.tag, "model": MODELS.get(a.model, a.model), "session": str(uuid.uuid4()), "cwd": cwd}
        start(a.tag, st, a.prompt_file, False)
    elif a.cmd == "resume":
        st = load(a.tag)
        if st.get("pid") and alive(st["pid"]):
            sys.exit(f"{a.tag} still running (pid {st['pid']})")
        start(a.tag, st, a.prompt_file, True)
    elif a.cmd == "wait":
        st = load(a.tag)
        while st.get("pid") and alive(st["pid"]):
            time.sleep(60)
        show(a.tag)
    elif a.cmd == "status":
        tags = [a.tag] if a.tag else sorted(f[:-5] for f in os.listdir(STATE) if f.endswith(".json"))
        for t in tags:
            show(t)
    elif a.cmd == "result":
        s = scan(a.tag)
        print(s["result"] if s["result"] is not None else "(no result yet)\nlast text: " + s["text"])
    elif a.cmd == "stop":
        st = load(a.tag)
        subprocess.run(["taskkill", "/T", "/F", "/PID", str(st["pid"])])
    elif a.cmd == "supervise":
        supervise(a)


def header(path):
    """Prompt-file header lines: '# key: value' at the top (model, after, what, role, cwd)."""
    h = {}
    for line in open(path, encoding="utf-8"):
        if not line.startswith("#"):
            break
        k, _, v = line[1:].partition(":")
        h[k.strip().lower()] = v.strip()
    return h


def record_done(tag, log):
    """Hand-back bookkeeping without the coordinator: result file + handback.py done."""
    s = scan(tag)
    if s.get("conversation"):
        st = load(tag); st["conversation"] = s["conversation"]; save(tag, st)
    res = str(s["result"] if s["result"] is not None else "(no result) last text: " + s["text"])
    with open(path(tag, "result.txt"), "w", encoding="utf-8") as f:
        f.write(res)
    wn = os.path.join(ROOT, "notes", "workers", f"{tag}.md")
    if not os.path.exists(wn):
        with open(wn, "w", encoding="utf-8") as f:
            f.write(f"# {tag}\n(headless worker wrote no notes file; hand-back in notes/headless/{tag}.result.txt)\n")
    summ = " ".join(res.split())[:400] + f" [HEADLESS {s['turns']} turns {s['cache_read'] / 1e6:.1f}M read]"
    hb = os.path.join(os.path.dirname(os.path.abspath(__file__)), "handback.py")
    subprocess.run([sys.executable, hb, "done", tag, "--summary", summ], capture_output=True)
    log.write(f"{datetime.now():%m-%d %H:%M} DONE {tag}: {summ[:200]}\n"); log.flush()


REAP_KEEP = {"integrator", "verify", "mybuild"}
LEDGER = os.path.join(ROOT, "notes", "landq", "ledger.md")
WT_ROOT = lr2paths.WT_ROOT


def landed_map():
    """tag -> set of short SHAs that LANDED (merge-queue ledger)."""
    out = {}
    if os.path.exists(LEDGER):
        for m in re.finditer(r"LANDED w/(\S+) @ ([0-9a-f]{7,})", open(LEDGER, encoding="utf-8", errors="replace").read()):
            out.setdefault(m.group(1), set()).add(m.group(2))
    return out


def reap(log):
    """Remove worktrees whose branch tip has LANDED, with no uncommitted tracked changes and no live worker.
    The branch is kept; only the folder (and its untracked build output) goes. coord* and REAP_KEEP are never reaped."""
    landed = landed_map()
    for tag in sorted(landed):
        d = os.path.join(WT_ROOT, tag)
        if tag in REAP_KEEP or tag.startswith("coord") or not os.path.isdir(d):
            continue
        if os.path.exists(path(tag, "json")):
            st = load(tag)
            if st.get("pid") and alive(st["pid"]):
                continue
        g = lambda *x: subprocess.run(["git", "-C", d] + list(x), capture_output=True, text=True).stdout.strip()
        tip = g("rev-parse", "HEAD")
        if not tip or not any(tip.startswith(s) for s in landed[tag]):
            continue
        if g("status", "--porcelain", "--untracked-files=no"):
            continue
        r = subprocess.run(["git", "-C", ROOT, "worktree", "remove", "--force", d], capture_output=True, text=True)
        log.write(f"{datetime.now():%m-%d %H:%M} REAP {tag} {'ok' if r.returncode == 0 else 'FAILED ' + r.stderr.strip()[:120]}\n")
        log.flush()


def fallback(tag, st, log):
    """An agy run ended without SUCCESS: mark its model exhausted, archive its log, relaunch on the next model."""
    old = st["model"]
    s = scan(tag)
    mark_exhausted(old, s.get("error"))
    new = pick_model(FALLBACK[old])
    n = len(st.get("runs", []))
    os.replace(path(tag, "jsonl"), path(tag, f"jsonl.{n}"))
    first = st["runs"][0]["prompt"] if st.get("runs") else None
    cont = path(tag, f"cont{n}.txt")
    with open(cont, "w", encoding="utf-8") as f:
        f.write(f"# model: {new}\n")
        f.write(f"NOTE: a previous worker on this unit ({old}) stopped before finishing (status {s.get('status')}: {s.get('error')}; probably a usage "
                f"limit). Your worktree may already hold its partial work: check `git status`, `git log --oneline -5`, the notes file "
                f"notes/workers/{tag}.md and the queue (tools/queue.sh status) before starting, and continue from there. Its last "
                f"message was: {str(s.get('text'))[:600]}\n\nThe original task follows.\n\n")
        if first and os.path.exists(first):
            f.write(open(first, encoding="utf-8").read())
    if not is_agy(new) and not is_pi(new):
        # Last step is our own Claude plan: do not start it here (quota stretch, user 2026-12-01). Queue the continuation in
        # the main todo folder; the Claude supervisor (--max N) runs it when a slot is free. The agy run is recorded as done.
        q = os.path.join(STATE, "todo", f"{tag}c.txt")
        body = open(cont, encoding="utf-8").read().replace(f"# model: {new}\n", "# model: opus\n# role: matcher\n"
                                                                 f"# what: continue {tag} after agy quota cut-off\n"
                                                                 f"# cwd: {st['cwd']}\n", 1)
        body = body.replace(f'You are "{tag}c"', f'You are "{tag}c"')
        open(q, "w", encoding="utf-8").write(body)
        record_done(tag, log)
        log.write(f"{datetime.now():%m-%d %H:%M} FALLBACK {tag} {old} -> QUEUED for Claude as {tag}c "
                  f"(status {s.get('status')}: {s.get('error')})\n"); log.flush()
        return False
    nst = {"tag": tag, "model": new, "session": str(uuid.uuid4()), "cwd": st["cwd"], "runs": st.get("runs", [])}
    start(tag, nst, cont, False)
    log.write(f"{datetime.now():%m-%d %H:%M} FALLBACK {tag} {old} -> {new} (status {s.get('status')}: {s.get('error')})\n"); log.flush()

    return True

def supervise(a):
    """Keep --max workers running from prompt files in --todo; return after --stop-after hand-backs (or when idle)."""
    todo = a.todo
    done_dir = os.path.join(todo, "launched")
    os.makedirs(done_dir, exist_ok=True)
    managed = set(a.adopt or [])
    finished, recorded = [], set()
    log = open(os.path.join(STATE, "supervisor.log"), "a", encoding="utf-8")
    log.write(f"{datetime.now():%m-%d %H:%M} START max {a.max} stop-after {a.stop_after} adopt {sorted(managed)}\n"); log.flush()
    while True:
        running = []
        for t in sorted(managed):
            st = load(t)
            if st.get("pid") and alive(st["pid"]):
                running.append(t)
            elif t not in recorded:
                if is_agy(st["model"]) and scan(t).get("status") != "SUCCESS" and st["model"] in FALLBACK:
                    if fallback(t, st, log):
                        running.append(t)
                    else:
                        recorded.add(t); finished.append(t)
                    continue
                record_done(t, log); recorded.add(t); finished.append(t)
        if len(finished) >= a.stop_after:
            break
        # '# after: X' waits until X's work has LANDED (or X was named in --done-before), not just until X exited
        done_tags = set(landed_map()) | set(a.done_before or [])
        pending = sorted(f for f in os.listdir(todo) if f.endswith(".txt"))
        for f in pending:
            if len(running) >= a.max:
                break
            p = os.path.join(todo, f)
            h = header(p)
            tag = f[:-4]
            after = [x for x in h.get("after", "").replace(",", " ").split() if x]
            if any(x not in done_tags for x in after):
                continue
            cwd = h.get("cwd") or ROOT
            st = {"tag": tag, "model": pick_model(MODELS.get(h.get("model", "opus"), h.get("model", "opus"))),
                  "session": str(uuid.uuid4()), "cwd": cwd}
            dst = os.path.join(done_dir, f)
            os.replace(p, dst)
            start(tag, st, dst, False)
            hb = os.path.join(os.path.dirname(os.path.abspath(__file__)), "handback.py")
            subprocess.run([sys.executable, hb, "launch", tag, "--model", h.get("model", "opus"), "--brief", "core",
                            "--role", h.get("role", "matcher"), "--what", h.get("what", tag) + " (headless)"],
                           capture_output=True)
            managed.add(tag); running.append(tag)
            log.write(f"{datetime.now():%m-%d %H:%M} LAUNCH {tag} ({st['model']})\n"); log.flush()
        if not running and not any(f.endswith(".txt") for f in os.listdir(todo)):
            break
        reap(log)
        time.sleep(60)
    print(f"supervisor stopped: {len(finished)} hand-backs; running {sorted(t for t in managed if t not in recorded)}")
    for t in finished:
        print(f"--- {t}")
        print(open(path(t, "result.txt"), encoding="utf-8").read()[:1500])


if __name__ == "__main__":
    main()
