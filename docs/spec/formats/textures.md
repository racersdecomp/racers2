# Textures: `.TGA`, `.MIP`, `.BIF`, `.IFL`, bitmap fonts

Verify for the DERIVED statements of this page unless noted: in loose-files mode, substitute or
remove an image or option file and compare the texture the game creates (its format, size and
content hash in a draw-call trace, [../oracles.md](../oracles.md)).

The game's texture source format is Truevision TGA. A `.MIP` file is a **TGA file with all mip
levels appended and an `AIF1` block in the TGA image-ID field**. The game can build `.MIP` files from
`.TGA` files and keeps them as a cache. `.BIF` text files carry per-image build options, and `.IFL`
files list the frames of animated textures. All binary values are little-endian.

COMMUNITY: that `.MIP` files are TGA images readable by ordinary TGA readers is noted on Rock
Raiders United (topic 8175, MD2 Blender add-on thread).

Checked on a retail copy [OBSERVED]: all 3,504 `.MIP` files have an image-ID length of 0x14 holding
an `AIF1` block; their image types are 8-bit palettised with 32-bit palette entries (3,022),
32-bit true colour (359) and 24-bit true colour (123); the descriptor byte is 0 in every file; and
every file's size equals 18 + 0x14 + palette size + the sum of the mip level sizes given by the
level count below. The archive also holds three plain `.TGA` files.

## TGA header

The standard 18-byte TGA header [COMMUNITY: Truevision TGA File Format Specification, version
2.0], with the game's use of each field:

| offset | size | field | game's use | known |
|---|---|---|---|---|
| 0x00 | 1 | ID length | 0x14 when an `AIF1` block is present; values up to 0xFF are skipped over | O (0x14); D (others) |
| 0x01 | 1 | colour map type | 1 with a palette | O |
| 0x02 | 1 | image type | 1 palettised, 2 true colour, 3 greyscale; the run-length types (9-11) are **not supported** | O (1, 2 in data); D (3, RLE) |
| 0x03 | 2 | first map entry | | O |
| 0x05 | 2 | map length | number of palette entries | O |
| 0x07 | 1 | map entry size | bits per palette entry: 24 or 32 | O (32 in `.MIP`); D (24) |
| 0x08 | 2 | x origin | ignored | D |
| 0x0A | 2 | y origin | ignored | D |
| 0x0C | 2 | width | | O |
| 0x0E | 2 | height | | O |
| 0x10 | 1 | bits per pixel | 8, 16, 24 or 32 | O (8, 24, 32); D (16) |
| 0x11 | 1 | descriptor | ignored: no vertical flip is applied whatever its value | D; verify by drawing a texture whose rows are asymmetric |

## The `AIF1` block (image-ID field)

When the ID length is 0x14 and the field begins with `AIF1`:

| offset | size | type | meaning | known |
|---|---|---|---|---|
| 0x00 | 4 | char[4] | `AIF1` | O |
| 0x04 | 4 | int32 | number of mip levels stored | O (it predicts the file size exactly) |
| 0x08 | 4 | int32 | "recommend compression" option | D (name from the `.BIF` keyword it is copied from) |
| 0x0C | 4 | int32 | "allow compression" option | D |
| 0x10 | 4 | int32 | "alpha channel" option | D |

Without the block the defaults are: 1 level, recommend 0, allow 1, alpha 0. A 32-bit image always
counts as having alpha. [DERIVED]

## Pixel data

Default for this section: layout OBSERVED (size check above); conversions DERIVED (verify: compare
the texture contents the game uploads, as hashed in a draw-call trace, with a decoder written to
these rules).

- **8 bpp.** The palette follows the header (and ID field). 24-bit entries are expanded to BGRA
  with alpha 0xFF; 32-bit entries are used as they are. Palette entry 255 becomes fully
  transparent if it is exactly `0xFF000000` after expansion (black, opaque). Then the levels follow,
  largest first, level *i* being (width >> *i*) × (height >> *i*) bytes.
- **16, 24 and 32 bpp.** The levels follow, largest first, packed at the file's depth. 16-bit
  pixels are read as X1R5G5B5 with **bit 15 set meaning transparent**; 24-bit pixels get alpha
  0xFF. All depths other than 8 bpp are held as 32 bpp.
- Rows are stored bottom-up or top-down exactly as the file has them; no flip is applied. [DERIVED]

When the game writes a `.MIP`, it writes the `AIF1` block and 32-bit palette entries; no TGA footer.
[OBSERVED: the shipped `.MIP` files have that form.]

## How a texture is found

Default for this section: DERIVED (verify: trace the files the game opens while loading a level).

1. The name is upper-cased. By extension: `.IFL` is an animated sequence (below); `.AVI` is a video
   texture; any other extension than `.TGA` is rejected.
2. With the high-resolution option on, `<dir>\HighRes\<name>.MIP` is tried first.
3. `<name>.MIP` is tried. If it is missing, `<name>.TGA` is loaded, a `.MIP` is built from it
   (below) and written, and the result is used.
4. Normal-mapped materials first try `<name>_NM.MIP`, a normal map the game computes from the
   image's brightness. Sky boxes load six faces with the suffixes `_RT _LF _DN _UP _BK _FR`.

## Building a `.MIP`

Default for this section: DERIVED (verify: delete a `.MIP` in loose-files mode, let the game rebuild
it from the `.TGA`, compare).

- **Level count**: floor(log2(min(width, height))) + 1, limited by the "mip maps" option (default
  100, meaning no limit). A file name containing `_PACKED` sets that default to 0, so only the top
  level is kept.
- **Alpha for 8-bit images**: if the alpha option is set, each palette entry's alpha becomes
  max(r, g, b).
- **Output**: `<NAME>.MIP`, plus the top level alone as `<name>.NOMIP`. The game never reads `.NOMIP`
  files back.

## `.BIF` option files

A text file next to the image: `<name>.BIF`, or else `ALL FILES.BIF` in the same directory. The whole
text is upper-cased and searched for these keywords; each value is the first run of decimal digits
after the keyword. [DERIVED; verify as for building a `.MIP`.]

| keyword | option | default when building |
|---|---|---|
| `MIP MAPS` | maximum mip level count | 100 (no limit) |
| `RECOMMEND COMPRESSION` | "recommend" | 1 |
| `ALLOW COMPRESSION` | "allow" | 1 |
| `ALPHA CHANNEL` | alpha | 0 |

The keywords contain spaces, not underscores. [DERIVED]

## Effect on the device texture

Default for this section: DERIVED (verify: trace the device's texture-creation calls; see
[../behaviour/rendering.md](../behaviour/rendering.md)).

- **Compressed formats.** When the device supports them, the compression options choose a DXT
  format, tried in this order: for opaque images DXT3, DXT1, DXT5, DXT2, DXT4; for images with
  alpha DXT3, DXT5, DXT2, DXT4. Whether "recommend" or "allow" is the deciding option depends on two
  render settings. [UNKNOWN: which two, beyond that they are quality-related.]
- **Size**: clamped to between 4 and min(device maximum, 1024), and rounded up to a power of two.
- **Memory**: on machines with less than 100 MB of physical memory, textures are reduced to 16 bits
  per pixel.
- **Detail**: at the two highest detail settings, images with more than four levels drop their top
  level.

## `.IFL` animated textures

A text file [OBSERVED: 38 in the retail archive, each naming `.TGA` frames]. Lines are split at any
character below 0x20; a line starting with `;` is a comment. A line containing `.TGA` names a frame,
resolved relative to the `.IFL` file's directory. Up to nine decimal digits after the `.TGA` give
the frame's duration (default 1). [DERIVED] The duration unit is one simulation tick (1/30 s).
[DERIVED; verify by timing an animated texture in a draw-call trace.]

## Bitmap fonts

A font is a TGA strip of fixed-width cells holding the characters of a charset string (by default the
upper- and lower-case letters, digits and punctuation). Glyph extents are found by scanning each
cell for empty columns: palette index 0xFF at 8 bpp, alpha 0 at 32 bpp. [DERIVED; verify: compare
glyph quad widths in a draw-call trace of a menu.]

## Open questions

- The two render settings that choose between "recommend" and "allow". [UNKNOWN]
- Whether `.NOMIP` files were used by any tool outside the game. [UNKNOWN]
