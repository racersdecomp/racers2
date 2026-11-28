"""headless.py - run pool workers as full headless Claude sessions (`claude -p`) instead of Agent-tool subagents.

Why: Agent subagents only write 5-minute prompt cache, so every build/queue wait > 5 min re-writes the whole context;
headless sessions write 1-hour cache (measured 2026-11-28, notes/queue.md).

  headless.py launch TAG --model opus|sonnet|fable --prompt-file F [--cwd DIR]
        start a detached worker; session id, pid and log path go to notes/headless/TAG.json; log = TAG.jsonl
  headless.py resume TAG --prompt-file F      continue the same session (same cache) with a new message
  headless.py wait TAG                        block until the worker exits, then print its status (run in background
                                              from the coordinator so the harness wakes you when it ends)
  headless.py status [TAG]                    alive?, turns, context size, tokens, last activity, last text
  headless.py result TAG                      the worker's final report (the hand-back text)
  headless.py stop TAG                        kill the worker
"""
import argparse, json, os, subprocess, sys, time, uuid
from datetime import datetime, timezone

ROOT = r"C:\Users\dcole\src\lr2"
STATE = os.path.join(ROOT, "notes", "headless")
MODELS = {"opus": "claude-opus-5-5", "sonnet": "claude-sonnet-5-5", "fable": "claude-fable-5-2", "haiku": "claude-haiku-5-5"}


def path(tag, ext):
    return os.path.join(STATE, f"{tag}.{ext}")


def load(tag):
    with open(path(tag, "json"), encoding="utf-8") as f:
        return json.load(f)


def save(tag, st):
    with open(path(tag, "json"), "w", encoding="utf-8") as f:
        json.dump(st, f, indent=1)


def alive(pid):
    out = subprocess.run(["tasklist", "/FI", f"PID eq {pid}", "/NH"], capture_output=True, text=True).stdout
    return str(pid) in out


def start(tag, st, prompt_file, resume):
    os.makedirs(STATE, exist_ok=True)
    cmd = ["claude", "-p", "--model", st["model"], "--dangerously-skip-permissions",
           "--output-format", "stream-json", "--verbose", "--name", tag]
    cmd += ["--resume", st["session"]] if resume else ["--session-id", st["session"]]
    log = open(path(tag, "jsonl"), "a", encoding="utf-8")
    flags = 0x00000008 | 0x00000200 | 0x08000000  # DETACHED_PROCESS | NEW_PROCESS_GROUP | NO_WINDOW
    p = subprocess.Popen(cmd, stdin=open(prompt_file, "rb"), stdout=log, stderr=subprocess.STDOUT,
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
    r = sub.add_parser("resume"); r.add_argument("tag"); r.add_argument("--prompt-file", required=True)
    for n in ("wait", "result", "stop"):
        sub.add_parser(n).add_argument("tag")
    sub.add_parser("status").add_argument("tag", nargs="?")
    a = ap.parse_args()

    if a.cmd == "launch":
        if os.path.exists(path(a.tag, "json")):
            st = load(a.tag)
            if st.get("pid") and alive(st["pid"]):
                sys.exit(f"{a.tag} already running (pid {st['pid']})")
        cwd = a.cwd or os.path.join(r"C:\Users\dcole\src\lr2-wt", a.tag)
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


if __name__ == "__main__":
    main()
