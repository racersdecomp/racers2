# The data archive: `FileList.Inf`, `Compress.Inf`, `GameData.gtc`

Almost all game data of the retail game lives in one archive made of three files in the install
directory. Together they represent one large uncompressed image, called `GameData.Dat` here (the
game's own name for it), that contains every data file back to back.

| file | role | known |
|---|---|---|
| `FileList.Inf` | catalogue: path, offset and size of every file inside the image | O, C |
| `Compress.Inf` | chunk table: where each 128 KiB chunk of the image is stored in `GameData.gtc` | O, C |
| `GameData.gtc` | the chunks, most of them compressed | O, C |

COMMUNITY: the three files and the 136-byte catalogue record are described on Rock Raiders United
(topic 2636, "LEGO Racers 2 / Drome archive format") and implemented by the UNGTC tool
(github.com/JrMasterModelBuilder/UNGTC). That source records the 20-byte chunk record of this game,
a 12-byte variant in the same developer's later Drome Racers, and an incorrect guess that the
compression is run-length coding.

All integers are 32-bit little-endian.

## `FileList.Inf`

No header and no count: the number of entries is the file size divided by 0x88.

| offset | size | type | meaning | known |
|---|---|---|---|---|
| 0x00 | 0x80 | char[128] | path, NUL-terminated and zero-padded; directories separated by `\` | O |
| 0x80 | 4 | int32 | offset of the file's data in the image | O |
| 0x84 | 4 | int32 | size in bytes (uncompressed) | O |

Checked on a retail copy [OBSERVED]: the file size is an exact multiple of 0x88 (5,767 entries);
every name is zero-padded after its terminator; every offset is a multiple of 0x800; offsets
increase monotonically with the entry index; the last file ends inside the last chunk that
`Compress.Inf` describes.

### Name matching

- A requested name matches an entry when the two are equal after both are upper-cased (ASCII
  `a`-`z` only) and compared over all 128 bytes, with zero bytes after the terminator. No other
  normalisation is applied: `/` and `\` are different characters, and no path is resolved.
  [DERIVED; verify: rebuild the archive with one entry's name changed in case or separator and see
  whether the game still finds the file.]
- While the archive is in use, a name that is not in the catalogue **cannot be opened**: the game
  does not fall back to a loose file of the same name in the install directory. [DERIVED; verify:
  remove an entry from a rebuilt `FileList.Inf`, place the file loose next to the archive, and
  observe that the game fails to load it.]
- Files in the user's own directories (settings, save games, screenshots) are always loose files,
  never looked up in the catalogue. [OBSERVED: they are created on disk outside the archive.]

## `Compress.Inf`

One record of 0x14 bytes for each 0x20000-byte (128 KiB) chunk of the image: record *i* covers
image bytes `[i × 0x20000, (i + 1) × 0x20000)`. No header; count = file size / 0x14.

| offset | size | type | meaning | known |
|---|---|---|---|---|
| 0x00 | 4 | int32 | offset of the chunk's slot in `GameData.gtc` | O |
| 0x04 | 4 | int32 | compressed size *C* in bytes | O |
| 0x08 | 4 | int32 | slot size *S* on disk; if *S* ≥ 0x20000 the chunk is stored uncompressed | O |
| 0x0C | 4 | int32 | small integer; 0 exactly for the stored chunks, 3 to 15 for compressed ones (3 in most). Meaning unknown; the game behaves the same when it is changed | O, C, U |
| 0x10 | 4 | int32 | small positive integer (1, 2, 3, 4 are the most common values). Meaning unknown | O, U |

Checked on a retail copy [OBSERVED]: 2,187 records, 260 of them stored; the slots lie back to back
from offset 0 and end exactly at the end of `GameData.gtc`; every slot size is a multiple of 0x800;
*C* ≤ *S* in every record.
COMMUNITY (RRU topic 2636): overwriting the two last fields with other values made no visible
difference to the game. Whether the game reads them at all: [DERIVED: it does not.]

`GameData.gtc` has no header of its own; it is reached only through these offsets. [OBSERVED]

## Reading a chunk

To read image byte *p*: chunk *i* = *p* div 0x20000, offset *p* mod 0x20000 within it. [OBSERVED]

- **Stored chunk** (*S* ≥ 0x20000): the first 0x20000 bytes of the slot are the chunk. [OBSERVED]
- **Compressed chunk**: the compressed stream is the **last** *C* bytes of the slot. The first
  *S* − *C* bytes are padding of unknown content and are ignored. [OBSERVED: decompressing the
  last *C* bytes of each slot with the scheme below yields the chunk; the padding content is
  UNKNOWN.]

## The compression scheme

LZ77-style: a sequence of tokens, each either a literal byte or a copy of earlier output. Flag bits
that distinguish the tokens come from 32-bit control words interleaved with the operand bytes.

Default for this section: OBSERVED. Check (done 2026-11-15): decompressing each of the 1,927
compressed chunks of a retail copy with this scheme yields exactly 0x20000 bytes, and the files cut out of the resulting image
pass every format check in this directory. (First established by DERIVED analysis; re-expressed
here as a stream specification and confirmed by the check.)

### Control bits

- The stream begins with a 32-bit little-endian control word. Its bits are used least significant
  first.
- Each flag bit is first *read* and later *released*. Releasing the 32nd bit of a control word
  immediately loads the next four bytes **at the current input position** as the new control word.
  The position at which control words appear in the byte stream therefore depends on when each bit
  is released, as fixed in the token table.

### Tokens

Bits are listed in the order they are read. "Released after operands" means the bit is released
after the token's operand bytes have been read; "released at once" means before any operand byte.

| flag bits | operands, in stream order | output | bit release |
|---|---|---|---|
| `0` | byte *b* | the byte *b* | the `0` after *b* |
| `1 0 x y` | byte *d* | copy of length 2 + 2·*x* + *y* (2 to 5) from distance 0x100 − *d* (1 to 256) | `1` at once; `0` and *x* after *d*; *y* after the copy |
| `1 1` | 16-bit LE word *w*, with *n* = *w* AND 7 non-zero | copy of length *n* + 2 (3 to 9) from distance 0x2000 − (*w* >> 3) (1 to 8192) | first `1` at once; second `1` after *w* |
| `1 1` | *w* with *n* = 0, then byte *e* | see below | first `1` at once; second `1` after all operands |

Extended form (*n* = 0): let distance *D* = 0x2000 − (*w* >> 3); if *e* AND 0x80 is set, add
0x2000 to *D* (distances up to 16 KiB). Let *k* = *e* AND 0x7F. Then:

- *k* = 1: **end of stream** (nothing further is read or released);
- *k* = 0: a 16-bit LE length follows *e*; copy that many bytes from distance *D*;
- otherwise: copy *k* + 2 bytes (4 to 129) from distance *D*.

A copy of length *L* from distance *D* appends, one byte at a time, the byte *D* positions before
the current end of the output, *L* times. When *D* < *L* the copy therefore repeats the last *D*
bytes (run-length behaviour).

### Writing

No compressor ships with the game. An encoder that emits only literals and the token forms above,
followed by the end marker, produces streams the game reads; whether the game needs a stream to end
exactly at 0x20000 output bytes is [UNKNOWN].

## The data-source setting

The game's file layer has a data-source setting (see [../interfaces.md](../interfaces.md#the-data-source-setting)).
In the retail configuration it is fixed to "archive", and the behaviour above applies. With the
setting changed to "loose files" the game reads the same paths from a directory tree in the
install directory instead. [COMMUNITY: Rock Raiders United topic 5293 documents the change as a
"developer mode" that runs the game from extracted files.]

## Open questions

- The meaning of the two last `Compress.Inf` fields and of the padding before a compressed stream.
  [UNKNOWN]
- Whether other data uses the same compression scheme with a header in front of it. [UNKNOWN]
