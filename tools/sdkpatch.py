"""Write a locally edited copy of a DirectX 8.0 SDK base-class source into the build directory.

The game's strmbase was built from a slightly different copy of the SDK's baseclasses than the 8.0 SDK on
disk (b220): the edits below were recovered from the original exe's code. No SDK source is stored in this
repository; CMake runs this at configure time and compiles the copy it writes.

usage: python tools/sdkpatch.py <SDK source file> <output file>
"""
import os
import sys

# file name -> [(old text, new text, expected number of occurrences)]
EDITS = {
    'amfilter.cpp': [
        # ~CBaseFilter (0x49e0d0) and ~CBasePin (0x49f220) test the name, free it and clear the member, the
        # same form CBaseFilter::JoinFilterGraph uses; the 8.0 SDK has a bare delete[] in both destructors.
        ('\n    delete[] m_pName;\n',
         '\n    if (m_pName) {\n        delete[] m_pName;\n        m_pName = NULL;\n    }\n', 2),
    ],
}


def main():
    src, out = sys.argv[1], sys.argv[2]
    text = open(src, 'rb').read().decode('latin-1')
    crlf = '\r\n' in text
    text = text.replace('\r\n', '\n')
    for old, new, count in EDITS.get(os.path.basename(src).lower(), []):
        n = text.count(old)
        if n != count:
            sys.exit('sdkpatch: %s: expected %d occurrence(s) of %r, found %d' % (src, count, old, n))
        text = text.replace(old, new)
    if crlf:
        text = text.replace('\n', '\r\n')
    data = text.encode('latin-1')
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    if not os.path.exists(out) or open(out, 'rb').read() != data:   # keep the mtime when nothing changed
        open(out, 'wb').write(data)


if __name__ == '__main__':
    main()
