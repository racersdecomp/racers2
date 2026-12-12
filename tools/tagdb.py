"""tagdb.py - worker tag allocation. You give a prefix, the database hands out the next free number.

  python tools/tagdb.py new PREFIX [--note TEXT]   reserve PREFIX<n+1> (n = highest number ever used with that prefix,
                                                   on disk or in the database) and print it
  python tools/tagdb.py show [PREFIX]              list tags (state, reserved / launched times, note)
  python tools/tagdb.py seed                       re-import tags already used on disk (runs on every open anyway)

Also reachable as `headless.py newtag PREFIX`. headless.py launch consults it (check_launch): a reserved tag launches;
an unseen tag is registered and launches (supervisor / handback auto-tags); a tag that was used before only relaunches
with the SAME prompt file content (qqueue restarts), otherwise it is refused unless --reuse.

The database is notes/headless/tags.db (SQLite, local to this machine; notes/headless/ is not in the notes repo).
"Used on disk" = notes/headless/TAG.json, notes/workers/TAG.md or an archived ~/lr2-transcripts-archive/headless/TAG.json.
A worktree dir <WT_ROOT>/TAG alone does not block a launch (qprep prepares it first) but newtag still skips such names.
"""
import argparse, hashlib, os, re, sqlite3, sys
from datetime import datetime

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lr2paths

NOTES = os.path.join(lr2paths.SHARED, "notes")
DB = os.path.join(NOTES, "headless", "tags.db")
ARCHIVE = os.path.join(os.path.expanduser("~"), "lr2-transcripts-archive", "headless")
PREFIX_RE = re.compile(r"^[a-z][a-z0-9_-]*[a-z_-]$|^[a-z]$")
SCHEMA = """CREATE TABLE IF NOT EXISTS tags (
  tag TEXT PRIMARY KEY, prefix TEXT, n INTEGER,
  state TEXT NOT NULL,          -- legacy (seen on disk before the db) | reserved | launched
  reserved_at TEXT, launched_at TEXT, prompt_sha TEXT, note TEXT)"""


def now():
    return datetime.now().isoformat(timespec="seconds")


def split(tag):
    m = re.match(r"^(.*?)(\d+)$", tag)
    return (m.group(1), int(m.group(2))) if m else (tag, None)


def disk_tags(worktrees=True):
    """Tags with a trace on disk. Worktree dirs count for allocation (newtag never hands out a name whose worktree
    exists) but not for refusing a launch: qprep.py creates the worktree BEFORE the launch (rga2a, 2026-12-07)."""
    seen = set()
    for d, ext in ((os.path.join(NOTES, "headless"), ".json"), (os.path.join(NOTES, "workers"), ".md"),
                   (ARCHIVE, ".json")):
        if os.path.isdir(d):
            seen.update(f[:-len(ext)] for f in os.listdir(d) if f.endswith(ext) and not f.startswith("_"))
    if worktrees and os.path.isdir(lr2paths.WT_ROOT):
        seen.update(f for f in os.listdir(lr2paths.WT_ROOT) if not f.startswith(("_", ".")))
    seen.discard("tags")
    return seen


def connect():
    os.makedirs(os.path.dirname(DB), exist_ok=True)
    db = sqlite3.connect(DB, timeout=30, isolation_level=None)
    db.execute(SCHEMA)
    seed(db)
    return db


def seed(db):
    known = {r[0] for r in db.execute("SELECT tag FROM tags")}
    new = [(t, *split(t)) for t in disk_tags(worktrees=False) - known]
    if new:
        db.executemany("INSERT OR IGNORE INTO tags(tag, prefix, n, state) VALUES (?, ?, ?, 'legacy')", new)


def new_tag(prefix, note=None):
    prefix = prefix.lower()
    if not PREFIX_RE.match(prefix):
        sys.exit(f"bad prefix {prefix!r}: letters (and - _ or inner digits), must not end in a digit")
    db = connect()
    db.execute("BEGIN IMMEDIATE")
    try:
        top = db.execute("SELECT MAX(n) FROM tags WHERE prefix = ?", (prefix,)).fetchone()[0] or 0
        tag = f"{prefix}{top + 1}"
        while tag in disk_tags():          # belt and braces: something on disk the seed did not classify
            top += 1
            tag = f"{prefix}{top + 1}"
        db.execute("INSERT INTO tags(tag, prefix, n, state, reserved_at, note) VALUES (?, ?, ?, 'reserved', ?, ?)",
                   (tag, prefix, top + 1, now(), note))
        db.execute("COMMIT")
    except BaseException:
        db.execute("ROLLBACK")
        raise
    return tag


def note(tag):
    """The --note given when `tag` was reserved (None if none). headless.py launch uses it as the dashboard task."""
    row = connect().execute("SELECT note FROM tags WHERE tag = ?", (tag,)).fetchone()
    return row[0].strip() if row and row[0] and row[0].strip() else None


def sha(prompt_file):
    try:
        return hashlib.sha256(open(prompt_file, "rb").read()).hexdigest()[:16]
    except OSError:
        return None


def check_launch(tag, prompt_file, reuse=False, legacy_restart=False):
    """Return None if `tag` may launch (and record the launch), else the refusal message."""
    db = connect()
    h = sha(prompt_file)
    db.execute("BEGIN IMMEDIATE")
    try:
        row = db.execute("SELECT state, prompt_sha, launched_at FROM tags WHERE tag = ?", (tag,)).fetchone()
        if row and not reuse:
            state, old_sha, launched_at = row
            if state == "legacy" and not legacy_restart:
                msg = f"{tag}: tag already used before the tag db (notes, json, worktree or archive)"
            elif state == "launched" and old_sha != h:
                msg = f"{tag}: tag already launched {launched_at} with a different prompt"
            else:
                msg = None
            if msg:
                db.execute("ROLLBACK")
                return (msg + f"; get a fresh one with `python tools/headless.py newtag {split(tag)[0] or tag}`"
                        " (or pass --reuse to continue the old unit on purpose)")
        p, n = split(tag)
        db.execute("INSERT INTO tags(tag, prefix, n, state) VALUES (?, ?, ?, 'launched') ON CONFLICT(tag) DO NOTHING",
                   (tag, p, n))
        db.execute("UPDATE tags SET state = 'launched', launched_at = ?, prompt_sha = ? WHERE tag = ?", (now(), h, tag))
        db.execute("COMMIT")
    except BaseException:
        db.execute("ROLLBACK")
        raise
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    n = sub.add_parser("new"); n.add_argument("prefix"); n.add_argument("--note")
    s = sub.add_parser("show"); s.add_argument("prefix", nargs="?")
    sub.add_parser("seed")
    a = ap.parse_args()
    if a.cmd == "new":
        print(new_tag(a.prefix, a.note))
    elif a.cmd == "seed":
        db = connect()
        print(db.execute("SELECT state, COUNT(*) FROM tags GROUP BY state").fetchall())
    else:
        db = connect()
        q = "SELECT tag, state, reserved_at, launched_at, note FROM tags"
        rows = db.execute(q + (" WHERE prefix = ? ORDER BY n" if a.prefix else " WHERE state != 'legacy' ORDER BY tag"),
                          (a.prefix,) if a.prefix else ()).fetchall()
        for r in rows:
            print("  ".join(str(x or "-") for x in r))


if __name__ == "__main__":
    main()
