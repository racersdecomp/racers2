# GAMEDATA.GTC: the data archive

Almost all game data on the retail disc lives in one archive. It is made of three files in the
install directory, which together emulate one large uncompressed file called `GameData.Dat`:

| file | role |
|---|---|
| `FileList.Inf` | catalogue: name, offset and size of every file inside the virtual `GameData.Dat` |
| `Compress.Inf` | chunk table: where each 128 KiB chunk of `GameData.Dat` is stored in the `.gtc` file |
| `GameData.gtc` | the chunks, mostly compressed |

All integers are 32-bit little-endian. The specification below is taken from the decompiled reader
(classes `cFileCat` and `cFile`, compilation units at 0x4a21f0 and 0x4a4570) and the decompressor at
0x4e7bb0. Every function cited is a byte-exact match with the original, with two exceptions: the
catalogue's singleton accessor (0x4a2500) and a relative-seek helper (0x4a2d20). The project's
extractor `tools/gtc.py` implements this specification.

## How a file is opened

- **Catalogue mode.** The catalogue code has a *mode*. The shipping game always runs in mode 3
  (catalogue in use). Mode 1 is a build mode that writes the catalogue (see below).
- **Opening for reading.** The archive's own files are excluded from the lookup: `cFile` passes the
  catalogue's own name strings for them, and the check compares string *pointers*, not text. Every
  other name is then looked up in the catalogue:
  - **found**: the file is served from the virtual `GameData.Dat` at the catalogue's offset;
  - **not found**: the open **fails**. There is no fall-back to a loose file while the catalogue is
    active.
- **Loose files.** These are used only when the catalogue is bypassed. A flag on the catalogue is
  set around reads and writes in the user directory: the settings file, save games, screenshots.
- **Redirect to the archive.** `GameData.Dat` itself is opened once, and the open is redirected:
  when the name compares equal to `GameData.dat` (case-insensitive) and an application flag is
  clear (inferred to be a development-build switch; the same flag enables an editor window), the
  file actually opened is `GameData.gtc`, flagged as compressed.

## FileList.Inf

No header and no count: the number of entries is the file size divided by 0x88.

| offset | size | type | meaning |
|---|---|---|---|
| 0x00 | 0x80 | char[128] | path, NUL-terminated, zero-padded. Directories separated by `\`, e.g. `game data\fonts\print_font.tga` |
| 0x80 | 4 | int32 | offset of the file's data in the virtual `GameData.Dat` |
| 0x84 | 4 | int32 | size in bytes (uncompressed) |

Lookup:

- **Normalisation.** After loading, every name is upper-cased in place (ASCII `a`-`z` only, over all
  128 bytes). The requested name is copied into a zeroed 128-byte buffer and upper-cased the same
  way.
- **Comparison** covers all 128 bytes as 32 dwords. Bytes after the terminator must therefore be zero
  on both sides. No other normalisation happens: `/` and `\` are different characters.
- **Search.** A linear scan starts at the index of the previous hit and wraps around: a locality
  cache, not a hash.

In the build mode, files are appended to `GameData.Dat` padded to a multiple of 0x800 bytes with
the fill byte 0xC7. The reader treats an image size that is not a multiple of 0x800 as an error
("offset misaligned"), so catalogue offsets are 0x800-aligned in practice.

## Compress.Inf

One record of 0x14 bytes for each 0x20000-byte (128 KiB) chunk of the virtual image: record *i*
covers bytes `[i * 0x20000, (i + 1) * 0x20000)`. No header; count = file size / 0x14.

| offset | size | type | meaning |
|---|---|---|---|
| 0x00 | 4 | int32 | offset of the chunk's slot in `GameData.gtc` |
| 0x04 | 4 | int32 | compressed size in bytes |
| 0x08 | 4 | int32 | slot size on disk; **if ≥ 0x20000, the chunk is stored uncompressed** |
| 0x0C | 4 | int32 | unknown (never read) |
| 0x10 | 4 | int32 | unknown (never read) |

`GameData.gtc` has no header of its own and is only reached through these offsets. The extractor
assumes the slots are stored back to back. That matches the data but is not required by the reader.

## Reading a chunk

A read at virtual position `pos` uses chunk `pos >> 17` and offset `pos & 0x1FFFF` within it. Reads
that cross chunk boundaries are split. One chunk at a time is cached in a 0x20080-byte buffer.

- **Stored chunk** (slot size ≥ 0x20000): exactly 0x20000 bytes are read.
- **Compressed chunk**: the whole slot is read so that it *ends* at buffer offset 0x20040. The
  decompressor then runs from `buffer + 0x20040 - compressedSize` into `buffer + 0`. So the
  compressed stream is **right-aligned** inside its slot, after any leading padding, and is unpacked
  in place, with output overtaking input from below. What the leading padding contains is not
  known; the reader never looks at it.

The reader seeks only if the previous read did not end where this slot starts.

## The compression scheme

LZ77-style, with literal/match flags taken one bit at a time from 32-bit control words interleaved
with the data.

**Control bits.** The stream starts with a 32-bit little-endian control word. Its bits are consumed
least significant first. When all 32 have been consumed, the next four bytes *at the current input
position* become the new control word. So control words appear in the byte stream exactly where the
previous one ran out, possibly between the bytes of a token's operands.

**Tokens:**

| flag bits | operands | meaning |
|---|---|---|
| `0` | 1 byte `b` | literal: output `b` |
| `1 0` | 1 byte `d`, then 2 more flag bits `x`, `y` | short match. Distance = 0x100 − `d` (1-256). Length = 2, +2 if `x` is set, +1 if `y` is set (2-5) |
| `1 1` | 16-bit LE word `w` | long match. Distance = 0x2000 − (`w` >> 3) (1-8192). If `n = w & 7` is non-zero, length = `n` + 2 (3-9) |
| `1 1` with `n = 0` | `w`, then 1 byte `e` | extended form. If `e & 0x80`: distance += 0x2000 (window up to 16 KiB). Then with `k = e & 0x7F`: `k = 1` ends the stream; `k = 0`: length is a following 16-bit LE value; otherwise length = `k` + 2 (4-129) |

After every token one more control bit is consumed, so the flag of the next token is the following
bit. Matches are copied one byte at a time from `output - distance`. Overlapping matches therefore
work as run-length repeats. Lengths are 16-bit.

The decompressor also takes a flag (not used for the archive) that skips a header first:
`*(int32*)(src + 0x0C) + 0x10` bytes. Some other data format compressed with the same scheme
presumably uses it. Which one is not established.

## Not in the binary

No code in the game writes `Compress.Inf` or `GameData.gtc`. They were presumably produced by an
offline tool from the `GameData.Dat` image that build mode writes.

## Open questions

- The meaning of the two unused `Compress.Inf` fields and of the padding at the start of a
  compressed slot.
- Which data, if any, uses the decompressor's header form.
