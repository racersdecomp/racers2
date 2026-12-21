"""Write a locally edited / trimmed copy of a DirectX 8.0 SDK base-class source into the build directory.

No SDK source is stored in this repository. The game statically links seven strmbase objects; CMake runs this
script at configure time on the user's own SDK copy (tools/dx8sdk) and compiles the copy it writes. A recipe below
says, for one SDK file, which edits to apply and which functions to keep or drop; the recipes are our own text,
recovered from the original exe's code.

usage: python tools/sdkpatch.py <SDK source file> <output file>
       python tools/sdkpatch.py --pch <VC6 directory> <creator source> <header> <output.pch> <cl options ...>
         writes the precompiled header of the base classes (cmake/lr2_libs.cmake). Skipped while the .pch is newer than
         every header next to the creator source and was made with the same command.

Recipe fields (all optional; applied in this order):
  edits     [(old text, new text, expected number of occurrences)] - literal replacements (b220).
  cut_from  marker text (exactly one occurrence): everything from the marker on is dropped.
  drop      [anchor]: each named function definition is removed.
  keep      [anchor]: only these function definitions are kept, in the listed order, behind the file's preamble
            (the text before the function named by `preamble_until`).
An anchor is text that occurs exactly once in the file, inside the first line of the function's signature; the
definition runs from that line (plus the return-type lines directly above it) to the brace that closes its body
and the rest of that line.

ctlutil.cpp, wxlist.cpp and mtype.cpp have no recipe: they are compiled whole, as in Microsoft's library. Their unused
members drop out at /OPT:REF but still take part in LINK's choice of fold survivors (notes/layout_rules.md section 12).
"""
import os
import subprocess
import sys

RECIPES = {
    'amfilter.cpp': {
        'edits': [
            # ~CBaseFilter (0x49e0d0) and ~CBasePin (0x49f220) test the name, free it and clear the member, the
            # same form CBaseFilter::JoinFilterGraph uses; the 8.0 SDK has a bare delete[] in both destructors.
            ('\n    delete[] m_pName;\n',
             '\n    if (m_pName) {\n        delete[] m_pName;\n        m_pName = NULL;\n    }\n', 2),
        ],
    },
}


def fail(msg):
    sys.exit('sdkpatch: ' + msg)


def once(text, s, what):
    n = text.count(s)
    if n != 1:
        fail('expected 1 occurrence of the %s %r, found %d' % (what, s, n))
    return text.index(s)


def body_end(text, i):
    """Index just past the '}' closing the first '{' at or after i (comments, strings and chars skipped)."""
    depth = 0
    n = len(text)
    while i < n:
        c = text[i]
        if text.startswith('//', i):
            i = text.find('\n', i)
            if i < 0:
                break
            continue
        if text.startswith('/*', i):
            i = text.index('*/', i + 2) + 2
            continue
        if c in '"\'':
            j = i + 1
            while text[j] != c:
                j += 2 if text[j] == '\\' else 1
            i = j + 1
            continue
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    fail('unbalanced braces')


def is_signature_head(line):
    s = line.strip()
    return bool(s) and not s.startswith(('//', '/*', '*', '}', '#')) and not s.endswith((';', '*/', '{', '}'))


def func_span(text, anchor):
    """(start, end) of the definition containing anchor: whole lines, return-type lines above included."""
    a = once(text, anchor, 'function anchor')
    start = text.rfind('\n', 0, a) + 1
    while start > 0:
        prev = text.rfind('\n', 0, start - 1) + 1
        if not is_signature_head(text[prev:start - 1]):
            break
        start = prev
    end = text.find('\n', body_end(text, a))
    return start, (len(text) if end < 0 else end + 1)


def apply(name, text):
    r = RECIPES.get(name, {})
    for old, new, count in r.get('edits', []):
        n = text.count(old)
        if n != count:
            fail('%s: expected %d occurrence(s) of %r, found %d' % (name, count, old, n))
        text = text.replace(old, new)
    if 'cut_from' in r:
        text = text[:once(text, r['cut_from'], 'cut marker')] + '\n'
    for anchor in r.get('drop', []):
        s, e = func_span(text, anchor)
        text = text[:s] + text[e:]
    if 'keep' in r:
        parts = [text[:func_span(text, r['preamble_until'])[0]]]
        for anchor in r['keep']:
            s, e = func_span(text, anchor)
            parts.append(text[s:e] + '\n')
        text = ''.join(parts)
    return text


def make_pch(argv):
    vc, src, header, out = [os.path.abspath(p) if i != 2 else p for i, p in enumerate(argv[:4])]
    # /Yd (complete debug information in every user object) is ignored when it comes before /Yc
    cmd = [os.path.join(vc, 'VC98', 'Bin', 'CL.EXE'), '/nologo', '/TP', '-c'] + argv[4:] + [
        '/Yc' + header, '/Yd', '/Fp' + out, '/Fo' + out + '.obj', src]
    stamp = out + '.cmd'
    folder = os.path.dirname(src)
    newest = max(os.path.getmtime(os.path.join(folder, f)) for f in os.listdir(folder) if f.lower().endswith('.h'))
    if os.path.exists(out) and os.path.exists(stamp) and open(stamp).read() == '\n'.join(cmd) and os.path.getmtime(out) > newest:
        return
    os.makedirs(os.path.dirname(out), exist_ok=True)
    for f in (out, out + '.obj', stamp):   # cl keeps part of an existing .pch
        if os.path.exists(f):
            os.remove(f)
    env = dict(os.environ)
    env['PATH'] = os.pathsep.join([os.path.join(vc, 'VC98', 'Bin'), os.path.join(vc, 'Common', 'MSDev98', 'Bin'), env.get('PATH', '')])
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, cwd=os.path.dirname(out))
    if r.returncode:
        fail('precompiled header failed:\n' + r.stdout + r.stderr)
    open(stamp, 'w').write('\n'.join(cmd))


def main():
    if len(sys.argv) > 5 and sys.argv[1] == '--pch':
        return make_pch(sys.argv[2:])
    if len(sys.argv) != 3:
        fail('usage: sdkpatch.py <SDK source file> <output file>')
    src, out = sys.argv[1], sys.argv[2]
    text = open(src, 'rb').read().decode('latin-1')
    crlf = '\r\n' in text
    text = apply(os.path.basename(src).lower(), text.replace('\r\n', '\n'))
    if crlf:
        text = text.replace('\n', '\r\n')
    data = text.encode('latin-1')
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    if not os.path.exists(out) or open(out, 'rb').read() != data:   # keep the mtime when nothing changed
        open(out, 'wb').write(data)


if __name__ == '__main__':
    main()
