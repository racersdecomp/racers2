#!/usr/bin/env python
"""rule.py <ID> [<ID> ...] | -k <keyword> [...] | --list | --selftest     (bd1, 2026-11-21)

Looks rules up in notes/matching_rules.md (the shared checkout's notes/, not in git) so a worker does not have to
carry the 155 KB book in context.
  rule.py G10 X16        print those rules in full (old IDs such as R1, R5b, W3 are mapped through the ID map)
  rule.py -k "fld st"    list IDs whose text contains ALL the keywords (case-insensitive), one line each
  rule.py Q | FL | FS | QS | N | O | P | Refuted   a whole section: header, preamble, entry titles
  rule.py N.2 | P.b20    an unnumbered bullet (section code . its tag or running number)
  rule.py --list         every ID with its one-line title
Other tools import annotate() to append "ID: one-line title" lines for the IDs they printed.
"""
import os
import re
import subprocess
import sys

ID_RE = re.compile(r'^- ([A-Z]{1,2}\d+[a-z]?)\b')
TOKEN_RE = re.compile(r'(?<![\w.#/-])([A-Z]{1,2}\d+[a-z]?)(?![\w])')


def shared_root():
    here = os.path.dirname(os.path.abspath(__file__))
    try:
        out = subprocess.run(['git', '-C', here, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                             capture_output=True, text=True, check=True).stdout.strip()
        return os.path.dirname(out)
    except Exception:
        return os.path.dirname(here)


def book_path():
    return os.environ.get('LR2_RULES') or os.path.join(shared_root(), 'notes', 'matching_rules.md')


_cache = {}
SECTIONS = {}


def load():
    """-> (entries: list of (id, text), oldmap: {old id: [new ids]})"""
    p = book_path()
    if p in _cache:
        return _cache[p]
    entries, old = [], {}
    cur = None
    in_map = False
    sec, nbul = None, 0
    pre = {}                                        # section code -> header + preamble lines
    with open(p, encoding='utf-8', errors='replace') as f:
        for line in f:
            line = line.rstrip('\n')
            if line.startswith('## '):
                if cur:
                    entries.append(cur)
                cur = None
                in_map = line.startswith('## ID map')
                m = re.match(r'## ([A-Za-z0-9]+)\b', line)
                sec, nbul = (m.group(1) if m else line[3:].split()[0]), 0
                pre[sec] = [line]
                continue
            if in_map:
                if line.startswith('|') and not line.startswith('|---'):
                    cells = [c.strip() for c in line.strip('|').split('|')]
                    for i in range(0, len(cells) - 1, 2):
                        news = re.findall(r'\b[A-Z]{1,2}\d+[a-z]?\b', cells[i + 1])
                        for o in re.findall(r'\b[A-Z]{1,2}\d+[a-z]?\b', cells[i]):
                            old.setdefault(o, []).extend(n for n in news if n not in old.get(o, []))
                continue
            m = ID_RE.match(line)
            if m:
                if cur:
                    entries.append(cur)
                cur = [m.group(1), line[2:]]
            elif line.startswith('- '):
                if cur:
                    entries.append(cur)
                nbul += 1
                mm = re.match(r'- ([a-z]{1,3}\d+)\b', line)
                cur = [('%s.%s' % (sec, mm.group(1))) if mm else ('%s.%d' % (sec, nbul)), line[2:]]
            elif cur is not None:
                cur[1] += '\n' + line
            elif sec is not None:
                pre[sec].append(line)
    if cur:
        entries.append(cur)
    SECTIONS.update(pre)
    for e in entries:                               # "S1 (old R1)" in the entry text
        m = re.match(r'[A-Z]{1,2}\d+[a-z]?\s*\(old ([^)]*)\)', e[1])
        if m:
            for o in re.findall(r'\b[A-Z]{1,2}\d+[a-z]?\b', m.group(1)):
                old.setdefault(o, [])
                if e[0] not in old[o]:
                    old[o].append(e[0])
    _cache[p] = (entries, old)
    return _cache[p]


def title(text, width=170):
    """one line: the entry text minus its ID, cut at the first sentence end or width"""
    t = ' '.join(text.split())
    m = re.match(r'[A-Z]{1,2}\d+[a-z]?\s*(\(old [^)]*\)\s*)?(.*)', t)
    body = m.group(2) if m else t
    body = body.replace('**', '')
    cut = re.search(r'(?<=[a-z\)`])\.\s', body)
    if cut and cut.start() < width:
        body = body[:cut.start() + 1]
    return body if len(body) <= width else body[:width - 3].rstrip() + '...'


def lookup(rid):
    """-> list of (id, text) for an ID or an old ID"""
    entries, old = load()
    hit = [(i, t) for i, t in entries if i == rid]
    if hit:
        return hit
    out = []
    for n in old.get(rid, []):
        out += [(i, t) for i, t in entries if i == n]
    return out


def annotate(text, old_ids=False, limit=14):
    """text + a footer 'ID: one-line title' for each rule ID the text cites (known IDs only)."""
    try:
        entries, old = load()
    except Exception:
        return text
    known = {i for i, _ in entries}
    seen, rows = set(), []
    for line in text.splitlines():
        if re.match(r'\s+[-+] ', line):             # disassembly lines
            continue
        for tok in TOKEN_RE.findall(line):
            if tok in seen:
                continue
            ids = [tok] if tok in known else (old.get(tok, []) if old_ids and re.search(r'rules?\b', line) else [])
            if not ids:
                continue
            seen.add(tok)
            for i in ids[:1]:
                h = lookup(i)
                if h:
                    rows.append('  %s%s: %s' % (tok, '' if i == tok else ' (= %s)' % i, title(h[0][1])))
    if not rows:
        return text
    more = '' if len(rows) <= limit else '\n  ... %d more: tools/rule.py <ID>' % (len(rows) - limit)
    return text.rstrip('\n') + '\nrule text (tools/rule.py <ID> for the full entry):\n' + '\n'.join(rows[:limit]) + more + '\n'


class Annotating:
    """context manager: stdout is collected and written once with the footer appended"""
    def __init__(self, old_ids=False):
        self.old_ids = old_ids

    def __enter__(self):
        import io
        self.real = sys.stdout
        self.buf = io.StringIO()
        sys.stdout = self.buf
        return self

    def __exit__(self, *a):
        sys.stdout = self.real
        self.real.write(annotate(self.buf.getvalue(), self.old_ids))
        return False


def run_main(fn, old_ids=False):
    """sys.exit(fn()) with the rule-text footer, except for machine-readable (--json) and selftest runs."""
    if any(a in ('--json', '--selftest') for a in sys.argv[1:]) or os.environ.get('RULE_NOTEXT'):
        sys.exit(fn())
    with Annotating(old_ids):
        rc = fn()
    sys.exit(rc)


def main(argv):
    if not argv or argv[0] in ('-h', '--help'):
        print(__doc__)
        return 0
    entries, old = load()
    if argv[0] == '--selftest':
        ids = [i for i, _ in entries]
        ok = all(len(i) for i in ids) and len(ids) > 150 and lookup('R1') and lookup('G10') and lookup('X16')
        print('rule.py selftest: %d entries, %d old-ID mappings: %s' % (len(ids), len(old), 'PASS' if ok else 'FAIL'))
        return 0 if ok else 1
    if argv[0] == '--list':
        for i, t in entries:
            print('%-5s %s' % (i, title(t)))
        return 0
    if argv[0] == '-k':
        kws = [k.lower() for k in argv[1:]]
        n = 0
        for i, t in entries:
            low = t.lower()
            if all(k in low for k in kws):
                print('%-5s %s' % (i, title(t)))
                n += 1
        if not n:
            print('no rule contains all of: ' + ' '.join(kws))
        return 0
    rc = 0
    for rid in argv:
        if rid in SECTIONS:                         # a section code: header, preamble, then its entry titles
            print('\n'.join(SECTIONS[rid]).strip('\n'))
            for i, t in entries:
                if i.startswith(rid + '.') or re.sub(r'\d.*', '', i) == rid:
                    print('%-7s %s' % (i, title(t)))
            print()
            continue
        hit = lookup(rid) or [(i, t) for i, t in entries if i.lower() == rid.lower()]
        if not hit:
            print('%s: no such rule (try rule.py -k <keyword>)' % rid)
            rc = 1
            continue
        for i, t in hit:
            print('%s%s' % (('[%s -> %s] ' % (rid, i)) if i != rid else '', t))
        print()
    return rc


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
