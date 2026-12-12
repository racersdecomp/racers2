"""tostatic.py (g10r4) - move a file-scope global into its class as a static data member, at EVERY site.

  python tools/ps2/tostatic.py SPEC [--src src] [--dry]
SPEC lines (tab or '|' separated, '#' comments):  header | Class | NewName | old_identifier
For each line:
  * the definition (the line after `// GLOBAL: LEGORACERS2 0x...` that defines old_identifier in a .cpp) becomes
    `<type> Class::NewName<dims><init>;` (`static` / `extern` dropped, `const` kept);
  * `static <type> NewName<dims>;` is added to the class in the header (after its first `public:`), tagged with the
    PS2 name and address;
  * every `extern ... old_identifier...;` declaration line is deleted;
  * every other use of old_identifier in src becomes `Class::NewName`.
Compile errors after it (a unit that used the global without seeing the class header) are fixed by hand.
"""
import argparse, os, re, sys


def load(p):
    return open(p, encoding='latin-1', newline='').read()


def save(p, t):
    open(p, 'w', encoding='latin-1', newline='').write(t)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('spec')
    ap.add_argument('--src', default='src')
    ap.add_argument('--dry', action='store_true')
    a = ap.parse_args()
    files = {f: load(os.path.join(a.src, f)) for f in os.listdir(a.src)
             if f.endswith(('.h', '.cpp')) and f != 'stubs_auto.cpp'}
    for ln in open(a.spec):
        ln = ln.strip()
        if not ln or ln.startswith('#'):
            continue
        hdr, cls, new, old = [x.strip() for x in re.split(r'[|\t]', ln)]
        q = cls + '::' + new
        word = re.compile(r'\b%s\b' % re.escape(old))
        # 1. definition
        dfile = dline = None
        for f, t in files.items():
            if not f.endswith('.cpp'):
                continue
            L = t.split('\n')
            for i, l in enumerate(L):
                if word.search(l) and i and re.search(r'GLOBAL:\s*LEGORACERS2', L[i - 1] + (L[i - 2] if i > 1 else '')) \
                        and not l.lstrip().startswith(('//', 'return')) and re.match(r'^(static |extern )?(const )?[\w:<>*& ]+?\b%s\b' % re.escape(old), l):
                    if l.lstrip().startswith('extern') and '=' not in l and '(' not in l:
                        continue
                    dfile, dline = f, i
                    break
            if dfile:
                break
        if not dfile:
            print('NO DEFINITION for', old)
            continue
        L = files[dfile].split('\n')
        d = L[dline]
        m = re.match(r'^(static |extern )?((?:const )?[\w:<>*& ]+?)\s*\b%s\b(\s*\[[^\]]*\])*(.*)$' % re.escape(old), d)
        typ, rest = m.group(2).strip(), d[m.end(2):]
        rest = word.sub('', rest, count=1)
        dims = re.match(r'^\s*((\[[^\]]*\])*)', rest).group(1)
        tail = rest[len(re.match(r'^\s*((\[[^\]]*\])*)', rest).group(0)):]
        if tail.lstrip().startswith('(') and not tail.lstrip().startswith('()'):
            print('CTOR-SYNTAX definition, fix by hand:', dfile, d)
        addr = re.search(r'0x[0-9a-fA-F]+', L[dline - 1]).group(0) if re.search(r'0x[0-9a-fA-F]+', L[dline - 1]) else '?'
        L[dline] = '%s %s%s%s' % (typ, q, dims, tail)
        files[dfile] = '\n'.join(L)
        # 2. header declaration
        ht = files[hdr]
        cm = re.search(r'^(class|struct)\s+%s\b[^;{]*\{[^\n]*\n' % re.escape(cls), ht, re.M)
        if not cm:
            print('NO CLASS', cls, 'in', hdr)
            continue
        pub = re.compile(r'^public:[^\n]*\n', re.M).search(ht, cm.end())
        end = ht.find('\n};', cm.end())
        at = pub.end() if pub and (end < 0 or pub.start() < end) else cm.end()
        # after the statics this tool already put there (keeps SPEC order)
        while re.match(r'\tstatic [^\n]*// PS2 [^\n]*\n', ht[at:]):
            at = ht.index('\n', at) + 1
        decl = '\tstatic %s %s%s; // PS2 %s (%s)\n' % (typ, new, dims, q, addr)
        files[hdr] = ht[:at] + decl + ht[at:]
        # 3. extern declarations + 4. uses
        for f in list(files):
            t = files[f]
            out = []
            for l in t.split('\n'):
                if word.search(l) and re.match(r'^\s*extern\b[^;=(]*\b%s\b[^;=(]*;\s*(//.*)?$' % re.escape(old), l):
                    continue
                if word.search(l) and not ('static ' in l and q in l) and l != files[dfile].split('\n')[dline]:
                    l = word.sub(q, l)
                out.append(l)
            files[f] = '\n'.join(out)
        print('%-40s <- %-22s def %s:%d  type %s%s' % (q, old, dfile, dline + 1, typ, dims))
    if not a.dry:
        for f, t in files.items():
            p = os.path.join(a.src, f)
            if load(p) != t:
                save(p, t)


if __name__ == '__main__':
    main()
