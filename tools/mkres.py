#!/usr/bin/env python
"""Copies the resources (.rsrc: the window icon 101 and the /options dialog 102) of the installed original exe into a
Win32 .res file for our link (sb2). Run at configure time by CMakeLists.txt; the output goes into the git-ignored build
directory only - never commit it (copyrighted data).

  python tools/mkres.py <original exe> <out.res>     exit 0 written, 1 error

Nothing is translated: every resource leaf (type, name, language, bytes) is written as a .res entry, in the order the
original stores the leaf data (OffsetToData): CVTRES lays the data out in .res order and sorts only the directory tree.
An unchanged output file is left alone, so the link that depends on it does not rerun. Readers at run time:
cWindow (LoadIconA 101, window.cpp), cLR2App::VTable0x90 (DialogBoxParamA 102 for the /options switch, app.cpp).
"""
import os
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
    image = pe.get_memory_mapped_image()
    leaves = []  # (data offset, .res entry)
    for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
        tid = t.id if t.name is None else str(t.name)
        for nm in t.directory.entries:
            nid = nm.id if nm.name is None else str(nm.name)
            for lg in nm.directory.entries:
                d = lg.data.struct
                data = image[d.OffsetToData:d.OffsetToData + d.Size]
                leaves.append((d.OffsetToData, entry(tid, nid, lg.id, data)))
    leaves.sort(key=lambda x: x[0])
    # the empty first entry marks a 32-bit .res file
    blob = entry(0, 0, 0, b"") + b"".join(e for _, e in leaves)
    if not os.path.exists(out) or open(out, "rb").read() != blob:
        with open(out, "wb") as f:
            f.write(blob)
    print(f"mkres: {len(leaves)} resources -> {out}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
