#!/usr/bin/env python
"""Copies the resources (.rsrc: the window icon 101 and the /options dialog 102) of the installed original exe into a
Win32 .res file for our link (sb2). Run at configure time by CMakeLists.txt; the output goes into the git-ignored build
directory only - never commit it (copyrighted data).

  python tools/mkres.py <original exe> <out.res>     exit 0 written, 1 error

Nothing is translated: every resource leaf (type, name, language, bytes) is written as a .res entry. Readers at run time:
cWindow (LoadIconA 101, window.cpp), cLR2App::VTable0x90 (DialogBoxParamA 102 for the /options switch, app.cpp).
"""
import struct
import sys

try:
    import pefile
except ImportError:
    sys.exit("mkres: pefile missing")


def name_field(v):
    """.res TYPE / NAME field: 0xFFFF + ordinal, or a NUL-terminated UTF-16 string."""
    if isinstance(v, int):
        return struct.pack("<HH", 0xFFFF, v)
    return v.encode("utf-16-le") + b"\0\0"


def entry(rtype, rname, lang, data):
    body = name_field(rtype) + name_field(rname)
    body += b"\0" * (-(8 + len(body)) % 4)  # DWORD-align before DataVersion
    body += struct.pack("<IHHII", 0, 0x1030, lang, 0, 0)  # DataVersion, MemoryFlags (moveable|pure|discardable), ...
    head = struct.pack("<II", len(data), 8 + len(body)) + body
    return head + data + b"\0" * (-len(data) % 4)


def main(src, out):
    pe = pefile.PE(src, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_RESOURCE"]])
    if not hasattr(pe, "DIRECTORY_ENTRY_RESOURCE"):
        sys.exit("mkres: no resources in " + src)
    res = [entry(0, 0, 0, b"")]  # the empty first entry that marks a 32-bit .res file
    n = 0
    for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
        tid = t.id if t.name is None else str(t.name)
        for nm in t.directory.entries:
            nid = nm.id if nm.name is None else str(nm.name)
            for lg in nm.directory.entries:
                d = lg.data.struct
                data = pe.get_memory_mapped_image()[d.OffsetToData:d.OffsetToData + d.Size]
                res.append(entry(tid, nid, lg.id, data))
                n += 1
    open(out, "wb").write(b"".join(res))
    print(f"mkres: {n} resources -> {out}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
