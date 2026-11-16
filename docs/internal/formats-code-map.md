# File formats: where the original reads them (internal)

> **Internal page.** It ties the clean-room format specifications in
> [../spec/formats/](../spec/formats/README.md) to the decompiled code. A clean-side implementer must
> not read it. The specifications themselves contain no addresses or code names; this page holds
> everything about the formats that was removed from them for that reason.

Addresses are original virtual addresses (image base 0x400000); look a function up with
`grep "0x4a2a30" src/`. "Byte-exact" means our source compiles to the original's bytes.

## Archive (`spec/formats/archive.md`)

- Reader classes `cFileCat` and `cFile`, compilation units at 0x4a21f0 and 0x4a4570; decompressor
  0x4e7bb0. All byte-exact except the catalogue singleton accessor (0x4a2500) and a relative-seek
  helper (0x4a2d20). The project's extractor `tools/gtc.py` implements the specification.
- Catalogue mode accessor 0x49ada0 (`return 3`; 0 loose, 1 archive builder, 2/3 archive). The
  community "developer mode" patch changes this constant.
- The archive's own files are excluded from the lookup by passing the catalogue's own name strings;
  the check compares string *pointers*, not text.
- Lookup 0x4a2a30: returns 1 with `*found = 0` for a name that is not in the list, and
  `cFile::FUN_004a21f0` opens a loose file only when it returns 0. Hence "no loose fall-back while
  the catalogue is active" (an older research note claimed the opposite; the code wins).
- The search is a linear scan starting at the previous hit (a locality cache).
- The redirect of `GameData.dat` to `GameData.gtc` is in file.cpp (flag 0x549b58 and the
  application's development flag, `FUN_0049a760()->VTable0x14()`).
- Chunk cache: one 0x20080-byte buffer; a compressed slot is read so that it ends at buffer offset
  0x20040 and is decompressed in place towards offset 0.
- The decompressor has a flag (unused for the archive) that first skips
  `*(int32*)(src + 0x0C) + 0x10` bytes of header. Which data uses it is not established.

## World files (`spec/formats/world.md`)

- Loader `cGmWorld` (constructor 0x49ae10, load 0x49ae80); streaming reader in its base (0x4e63b0,
  static 0x20000-byte buffer); path built by the game manager (0x408910); layer push 0x49b190.
- Factory lookup 0x4bd150 (binary search, case-insensitive), creation 0x4bd1b0; a factory may return
  the value 1 instead of an object pointer, meaning "nothing to keep".
- Decompilation names: `sName24` (24-byte name), `sObjectDesc` (description head),
  `sLayerManagerDesc`.
- Run-time-only flag bits: 0x01000000 (record dropped by the loader), 0x00800000 (initialised),
  bit 0 (forced on by the `cObject` constructor).

## Textures (`spec/formats/textures.md`)

- Image reader / writer `sTgaImage` (0x4f54a0, 0x4f5a10); texture loader (0x4bfa60, 0x4c0b70,
  0x4c00c0); mip builder 0x4da5e0; option reader 0x4da9f0 (99.4%, symbol-name difference only).
- The TGA type/depth checks are compiled only into the development configuration.
- An earlier version of our source searched for the `.BIF` keywords with underscores; fixed.

## Models (`spec/formats/models.md`)

- `.MD2` loader 0x4a7d40 (body 0x4a8140), not byte-exact. `cSkeleton` loads `.BSB` (0x4c1f50);
  `.BSA` loader 0x4f6610; `.BCD` loader 0x4035d0.

## Audio (`spec/formats/audio.md`)

- Sound names rewritten `.vag` -> `.aif` at 0x4b09b0; container loader 0x502fc0.
- Music path built at 0x40a290; WAVE parser 0x4f14e0; MS-ADPCM decoder 0x4f1d70.
- Ogg Vorbis streaming player 0x4f2110 (the source calls it the commentary player; name inferred
  from the sound manager's queue).

## Other formats (`spec/formats/other.md`)

- Localised strings: cLocalisation, 0x4b75c0 (load), 0x4b77b0 (fix-up of the offsets), 0x4b7910
  (key lookup by binary search over a lookup table sorted at load by 0x4b7a60), 0x4b78c0 (index
  lookup). The file's records are not sorted; the old docs said the records were binary-searched.
- `LR2.cfg`: read 0x49b5d0, write 0x49b780.
- `GameSave`: write 0x429400, read 0x428540 / 0x4285a0, checksum 0x428620.
- `ControlData.dat`: 0x4b90b0 (save), 0x4b9190 (load).
- Disc check 0x40a6d0.
