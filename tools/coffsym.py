"""Minimal COFF (.obj) reader: external symbols defined / referenced by an object file.

read(path) -> (defined, undefined, reloc_targets)
  defined        set of external symbol names with a section (incl. COMDAT) or a common size
  undefined      set of external symbol names the object needs from elsewhere
  reloc_targets  set of symbol names referenced by relocations in non-debug sections
"""
import struct


def read(path):
	data = open(path, 'rb').read()
	machine, nsect, _ts, symptr, nsym, optsize, _ch = struct.unpack_from('<HHIIIHH', data, 0)
	if machine != 0x14c:
		raise ValueError('%s: not an i386 COFF object' % path)
	strtab = symptr + nsym * 18
	names = {}
	defined, undefined = set(), set()

	def symname(raw):
		if raw[:4] == b'\0\0\0\0':
			off = struct.unpack_from('<I', raw, 4)[0]
			end = data.index(b'\0', strtab + off)
			return data[strtab + off:end].decode('latin-1')
		return raw.rstrip(b'\0').decode('latin-1')

	i = 0
	while i < nsym:
		o = symptr + i * 18
		raw = data[o:o + 8]
		value, secnum, _typ, sclass, naux = struct.unpack_from('<IhHBB', data, o + 8)
		if sclass == 2:   # IMAGE_SYM_CLASS_EXTERNAL
			n = symname(raw)
			names[i] = n
			if secnum == 0 and value == 0:
				undefined.add(n)
			elif secnum != 0 or value != 0:
				defined.add(n)
		elif sclass in (3, 6):
			names[i] = None
		i += 1 + naux
	relocs = set()
	sh = 20 + optsize
	for k in range(nsect):
		o = sh + k * 40
		sname = data[o:o + 8].rstrip(b'\0')
		if sname.startswith(b'.debug'):
			continue
		ptrrel, = struct.unpack_from('<I', data, o + 24)
		nrel, = struct.unpack_from('<H', data, o + 32)
		for r in range(nrel):
			_va, si, _t = struct.unpack_from('<IIH', data, ptrrel + r * 10)
			n = names.get(si)
			if n:
				relocs.add(n)
	return defined, undefined, relocs
