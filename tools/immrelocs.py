"""reccmp hook (installed by tools/pysite/sitecustomize.py): do not read a plain constant as an address.

reccmp guesses whether an instruction immediate is an address from its value (neither image has a relocation table),
separately for each side. A constant such as 5,000,000 (0x4c4b40) in CBaseVideoRenderer::OnDirectRender becomes
"<OFFSET1>" in the original and the name of whatever of OUR functions happens to start there in the rebuild, so
byte-identical code scores below 100%.

Before a function is compared, a value V is declared a plain number (left as hex on BOTH sides) when all of:
  - V is inside the rebuilt image's address range,
  - the same four bytes occur in the original function and in ours,
  - our .obj holds the function's code and has NO relocation at any place where V occurs in it.
A real reference to a symbol always has a relocation in the .obj, so it is symbolised as before. If no .obj section
matches the function's bytes (or the matches disagree), nothing changes. LR2_NOIMMRELOCS=1 disables the hook.
"""
import bisect
import glob
import os
import struct
import sys

_SCN_CODE = 0x20
_SCN_NRELOC_OVFL = 0x01000000
_cache = {}


def code_sections(path):
    """[(data, [offsets of the relocated dwords, sorted], [symbol offsets])] for the code sections of one COFF object."""
    with open(path, 'rb') as f:
        b = f.read()
    if len(b) < 20:
        return []
    machine, nsec, _, symptr, nsym, optsize, _ = struct.unpack_from('<HHIIIHH', b, 0)
    if machine != 0x14C:  # not a plain i386 object (e.g. an LTCG or import object)
        return []
    starts = {}
    i = 0
    while i < nsym:
        _, value, sec, _, cls, naux = struct.unpack_from('<8sIhHBB', b, symptr + 18 * i)
        if sec > 0 and cls in (2, 3):  # external, static
            starts.setdefault(sec, set()).add(value)
        i += 1 + naux
    out = []
    for n in range(nsec):
        _, _, _, size, ptr, rptr, _, nrel, _, flags = struct.unpack_from('<8sIIIIIIHHI', b, 20 + optsize + 40 * n)
        if not flags & _SCN_CODE or not ptr:
            continue
        first = 0
        if flags & _SCN_NRELOC_OVFL and nrel == 0xFFFF:
            nrel = struct.unpack_from('<I', b, rptr)[0]
            first = 1
        relocs = {struct.unpack_from('<I', b, rptr + 10 * k)[0] for k in range(first, nrel)}
        out.append((b[ptr:ptr + size], sorted(relocs), sorted(starts.get(n + 1, ()))))
    return out


def objects(build_dir):
    if build_dir not in _cache:
        secs = []
        for p in glob.glob(os.path.join(glob.escape(build_dir), 'CMakeFiles', '**', '*.obj'), recursive=True):
            try:
                secs.extend(code_sections(p))
            except (OSError, struct.error):
                pass
        _cache[build_dir] = secs
    return _cache[build_dir]


def occurrences(data, pattern):
    i = data.find(pattern)
    while i >= 0:
        yield i
        i = data.find(pattern, i + 1)


def same_code(ours, data, start, relocs):
    """Do the linked bytes `ours` equal the object bytes at `start`, ignoring relocated dwords?"""
    n = len(ours)
    pos = 0
    for i in range(bisect.bisect_left(relocs, start - 3), bisect.bisect_left(relocs, start + n)):
        r = relocs[i] - start
        if r > pos and ours[pos:r] != data[start + pos:start + r]:
            return False
        pos = max(pos, r + 4)
    return ours[pos:] == data[start + pos:start + n]


def unrelocated(ours, values, sections):
    """The subset of `values` that has no relocation at any occurrence, in every object section matching `ours`."""
    found = []
    for data, relocs, starts in sections:
        for s in starts:
            # the linker's function size may include alignment padding past the end of the section
            n = min(len(ours), len(data) - s)
            if n < 8 or n < len(ours) - 15:
                continue
            if data[s] == ours[0] and same_code(ours[:n], data, s, relocs):  # byte 0 is an opcode, never relocated
                sites = set(relocs)
                found.append({v for v in values
                              if all(s + o not in sites for o in occurrences(ours[:n], struct.pack('<I', v)))
                              and struct.pack('<I', v) in ours[:n]})
    return set.intersection(*found) if found else set()


def candidates(orig, ours, lo, hi):
    out = set()
    for i in range(len(ours) - 3):
        v = struct.unpack_from('<I', ours, i)[0]
        if lo <= v < hi and ours[i:i + 4] in orig:
            out.add(v)
    return out


def plain_values(comparator, match):
    from reccmp.types import ImageId
    orig_size = match.size(ImageId.ORIG)
    size = match.size(ImageId.RECOMP) or orig_size
    if not size:
        return set()
    image = comparator.recomp_bin
    ours = bytes(image.read(match.recomp_addr, size))
    orig = bytes(comparator.orig_bin.read(match.orig_addr, orig_size or size))
    hi = max(s.virtual_range.stop for s in image.sections)
    values = candidates(orig, ours, image.imagebase, hi)
    if not values:
        return set()
    sections = getattr(comparator, 'lr2_sections', None)  # set by a scorer that compares bytes not in the build
    if sections is None:
        sections = objects(os.path.dirname(os.path.abspath(str(image.filepath))))
    return unrelocated(ours, values, sections)


def install(core):
    """core: the freshly imported module reccmp.compare.core"""
    if os.environ.get('LR2_NOIMMRELOCS'):
        return
    from reccmp.compare.asm.parse import ParseAsm
    from reccmp.compare.asm.replacement import OperandType
    orig_is_addr = ParseAsm.is_addr
    orig_annotated = ParseAsm.hex_replace_annotated
    comparator_class = core.FunctionComparator
    orig_compare = comparator_class.compare_function

    def is_addr(self, value, operand):
        if operand == OperandType.IMMEDIATE and value in getattr(self, 'lr2_plain', ()):
            return False
        return orig_is_addr(self, value, operand)

    def hex_replace_annotated(self, match):  # `cmp` immediates do not go through is_addr
        if int(match.group(1), 16) in getattr(self, 'lr2_plain', ()):
            return match.group(0)
        return orig_annotated(self, match)

    def compare_function(self, match):
        try:
            plain = plain_values(self, match)
        except Exception as ex:  # never break the comparison
            sys.stderr.write('immrelocs: skipped 0x%x (%s: %s)\n' % (match.orig_addr, type(ex).__name__, ex))
            plain = set()
        parsers = (self.orig_sanitize, self.recomp_sanitize)
        for p in parsers:
            p.lr2_plain = plain
        try:
            return orig_compare(self, match)
        finally:
            for p in parsers:
                p.lr2_plain = set()

    ParseAsm.is_addr = is_addr
    ParseAsm.hex_replace_annotated = hex_replace_annotated
    comparator_class.compare_function = compare_function
