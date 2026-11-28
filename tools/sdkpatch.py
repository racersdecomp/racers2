"""Write a locally edited / trimmed copy of a DirectX 8.0 SDK base-class source into the build directory.

No SDK source is stored in this repository. The game statically links seven strmbase objects; CMake runs this
script at configure time on the user's own SDK copy (tools/dx8sdk) and compiles the copy it writes. A recipe below
says, for one SDK file, which edits to apply and which functions to keep or drop; the recipes are our own text,
recovered from the original exe's code.

usage: python tools/sdkpatch.py <SDK source file> <output file>

Recipe fields (all optional; applied in this order):
  edits     [(old text, new text, expected number of occurrences)] - literal replacements (b220).
  cut_from  marker text (exactly one occurrence): everything from the marker on is dropped.
  drop      [anchor]: each named function definition is removed.
  keep      [anchor]: only these function definitions are kept, in the listed order, behind the file's preamble
            (the text before the function named by `preamble_until`).
An anchor is text that occurs exactly once in the file, inside the first line of the function's signature; the
definition runs from that line (plus the return-type lines directly above it) to the brace that closes its body
and the rest of that line.

Why trimmed copies: the original's ctlutil.obj, wxlist.obj and mtype.obj contain only the members the game links
(the rest dropped out at /OPT:REF), and the linker's choice of which copy of an identical (/OPT:ICF-folded) body to
keep moves when the set of COMDATs in the link changes (tools/foldsyms.py). Compiling exactly the member set that
the former src/ reproductions had keeps every fold, and so the layout, as it was (sdk1, 2026-11-28).
"""
import os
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
    # ctlutil.obj 0x4a0c50 - 0x4a1c90: CBaseDispatch, CMediaPosition, CPosPassThru, CRendererPosPassThru. The file is
    # cut where CSourceSeeking starts (CSourceSeeking, CSourcePosition, CBasicAudio, CBaseVideoWindow, CBaseBasicVideo,
    # CDispParams, CDeferredCommand, CCmdQueue are not in the game). CMediaControl / CMediaEvent (before the cut) are
    # compiled and dropped at /OPT:REF (the unit is built with /Gy, cmake/lr2_libs.cmake).
    'ctlutil.cpp': {
        'cut_from': '\n// -- CSourceSeeking implementation ------------\n',
        'drop': [
            'CRendererPosPassThru::RegisterMediaTime(LONGLONG StartTime',   # the overload is not in the game
        ],
    },
    # wxlist.obj 0x4a1ca0 - 0x4a1ea0 (CNodeCache::~CNodeCache, inline in wxlist.h, is emitted for the ~CBaseList
    # unwind handler). GetHeadPositionI is folded (/OPT:ICF) into sIdPair::GetKey at 0x5078b0.
    'wxlist.cpp': {
        'preamble_until': 'CBaseList::CBaseList(TCHAR *pName,',
        'keep': [
            'CBaseList::CBaseList(TCHAR *pName) :',
            'CBaseList::~CBaseList()',
            'void CBaseList::RemoveAll()',
            'POSITION CBaseList::GetHeadPositionI() const',
            'void *CBaseList::GetNextI(POSITION& rp) const',
            'void *CBaseList::GetI(POSITION p) const',
            'POSITION CBaseList::FindI( void * pObj) const',
            'POSITION CBaseList::AddTailI(void *pObject)',
            'BOOL CBaseList::AddTail(CBaseList *pList)',
            # lay22: referenced only from wxutil code that /OPT:REF drops; compiled so that nothing in the link is
            # unresolved (no stubs object). They drop out again, as from the original's full wxlist.obj.
            'void *CBaseList::RemoveHeadI()',
            'void *CBaseList::RemoveI(POSITION pos)',
        ],
    },
    # mtype.obj 0x4a1ec0 - 0x4a2100.
    'mtype.cpp': {
        'preamble_until': 'CMediaType::~CMediaType()',
        'keep': [
            'CMediaType::~CMediaType()',
            'CMediaType::CMediaType()',
            'CMediaType::operator=(const AM_MEDIA_TYPE& rt)',
            'CMediaType::operator=(const CMediaType& rt)',
            'void CMediaType::InitMediaType()',
            'CMediaType::IsPartiallySpecified(void) const',
            'CMediaType::MatchesPartial(const CMediaType* ppartial) const',
            'void WINAPI DeleteMediaType(AM_MEDIA_TYPE *pmt)',
            'void WINAPI CopyMediaType(AM_MEDIA_TYPE *pmtTarget, const AM_MEDIA_TYPE *pmtSource)',
            'void WINAPI FreeMediaType(AM_MEDIA_TYPE& mt)',
            # lay22: referenced only from amfilter code that /OPT:REF drops; compiled so nothing is unresolved.
            'CMediaType::CMediaType(const AM_MEDIA_TYPE& rt)',
            'AM_MEDIA_TYPE * WINAPI CreateMediaType(AM_MEDIA_TYPE const *pSrc)',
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


def main():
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
