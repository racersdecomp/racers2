# Textures: `.TGA`, `.MIP`, `.BIF`, `.IFL`

The game's texture source format is Truevision TGA. A `.MIP` file is a **TGA file with all mip
levels appended and an extension block in the TGA image-ID field**. The engine generates `.MIP`
files from `.TGA` files on demand and keeps them as a cache. `.BIF` text files carry per-image
build options, and `.IFL` files list the frames of animated textures. All binary values are
little-endian.

Code: the image reader and writer `sTgaImage` (0x4f54a0, 0x4f5a10), the texture loader (0x4bfa60,
0x4c0b70, 0x4c00c0), the mip builder (0x4da5e0), and the option reader (0x4da9f0). The option reader
is at 99.4% match; the remaining difference is a symbol name, not code.

## TGA header (as read by the game)

The standard 18-byte TGA header, byte-packed:

| offset | size | field | game's use |
|---|---|---|---|
| 0x00 | 1 | ID length | 0x14 with an `AIF1` block (below); up to 0x100 accepted |
| 0x01 | 1 | colour map type | |
| 0x02 | 1 | image type | 1 palettised, 2 true colour, 3 greyscale; **RLE types are not supported** |
| 0x03 | 2 | first map entry | |
| 0x05 | 2 | map length | palette entries (low 9 bits kept) |
| 0x07 | 1 | map entry size | bits per palette entry: 24 or 32 |
| 0x08 | 2 | x origin | ignored |
| 0x0A | 2 | y origin | ignored |
| 0x0C | 2 | width | |
| 0x0E | 2 | height | |
| 0x10 | 1 | bits per pixel | 8, 16, 24 or 32 |
| 0x11 | 1 | descriptor | ignored (no vertical flip is applied) |

The type and depth checks only run in the development configuration.

## The `AIF1` block (image-ID field)

If the ID length is 0x14 and the ID field begins with `AIF1` (0x31464941), it is read as:

| offset | size | type | meaning |
|---|---|---|---|
| 0x00 | 4 | char[4] | `AIF1` |
| 0x04 | 4 | int32 | number of mip levels stored |
| 0x08 | 4 | int32 | "recommend compression" option |
| 0x0C | 4 | int32 | "allow compression" option |
| 0x10 | 4 | int32 | "alpha channel" option |

Without the block the defaults are: 1 level, recommend 0, allow 1, alpha 0. A 32-bit image always
counts as having alpha. Extra ID bytes beyond 0x14 are skipped.

## Pixel data

- **8 bpp.** The palette follows the header. 24-bit entries are expanded to 4 bytes (BGRA) with
  alpha 0xFF; 32-bit entries are used as they are. Palette entry 255 becomes fully transparent if it
  is exactly `0xFF000000` after expansion [behaviour from code; inferred to be a colour-key
  convention]. Then the levels follow, largest first, each `(width >> i) × (height >> i)` bytes.
- **16, 24 and 32 bpp.** The levels follow, largest first, packed at the file's depth. At upload,
  16-bit pixels are read as X1R5G5B5 with **bit 15 set meaning transparent**, and 24-bit pixels get
  alpha 0xFF. Everything except 8 bpp becomes 32 bpp in memory.

The writer emits the `AIF1` block and a 32-bit palette when the file name ends in `.MIP`. Otherwise
it writes a plain TGA with a 24-bit palette. No TGA footer is written.

## How a texture is found

1. The name is upper-cased. Extensions:
   - `.IFL`: an animated sequence;
   - `.AVI`: handed to a separate renderer method [inferred: a video texture];
   - anything other than `.TGA`: rejected.
2. With the high-resolution option on, `<dir>\HighRes\<name>.MIP` is tried first.
3. `<name>.MIP` is tried. If it is missing, `<name>.TGA` is loaded, a `.MIP` is built from it
   (below), and the result is loaded.
4. Special texture types:
   - normal-mapped materials first try `<name>_NM.MIP`, a normal map the engine computes from the
     image's brightness;
   - sky boxes load six faces with the suffixes `_RT _LF _DN _UP _BK _FR`.

## Building a `.MIP`

- **Level count.** It is log2(min(width, height)) + 1, limited by the "mip maps" option (default
  100, meaning no limit). A name containing `_PACKED` sets the default to 0, so only the top level is
  kept.
- **Alpha for 8-bit images.** If the alpha option is set, each palette entry's alpha becomes
  max(r, g, b).
- **Output.** It writes `<NAME>.MIP`, plus the top level alone as `<name>.NOMIP`. Nothing in the
  game reads `.NOMIP` back.

## `.BIF` option files

A text file next to the image: `<name>.BIF`, or else `ALL FILES.BIF` in the same directory. The
whole text is upper-cased and searched (substring search) for these keywords. Each value is the
first run of decimal digits after the keyword.

| keyword | option | default when building |
|---|---|---|
| `MIP MAPS` | maximum mip level | 100 (no limit) |
| `RECOMMEND COMPRESSION` | stored as "recommend" | 1 |
| `ALLOW COMPRESSION` | stored as "allow" | 1 |
| `ALPHA CHANNEL` | alpha | 0 |

The keywords contain **spaces**. An earlier version of the decompiled source used underscores; that
was a bug the project fixed.

## Effect at upload

The compression options select between DXT formats when the device supports them: the opaque list
is DXT3, DXT1, DXT5, DXT2, DXT4; the alpha list is DXT3, DXT5, DXT2, DXT4. Which option applies,
"recommend" or "allow", depends on two renderer settings [inferred: texture quality and detail
levels].

- **Size.** Texture sizes are clamped to between 4 and min(device maximum, 1024) and rounded up to a
  power of two.
- **Memory.** On machines with less than 100 MB of physical memory, textures are reduced to 16-bit.
- **Detail.** At the two highest detail settings, images with more than four levels drop their top
  level.

## `.IFL` animated textures

A text file. Lines are split at any character below 0x20, and a line starting with `;` is a comment.
A line containing `.TGA` names a frame, resolved relative to the `.IFL` file's directory. Up to nine
digits after the `.TGA` give the frame's duration (default 1). Durations are accumulated and scaled
to the game clock [inferred: units of 1/30 s].

## Bitmap fonts

A font is a TGA strip of fixed-width cells holding the characters of a charset string (default:
`A-Z a-z 0-9` plus punctuation). Glyph extents are found by scanning for empty columns, where empty
means palette index 0xFF at 8 bpp or alpha 0 at 32 bpp.

## Open questions

- The exact role of the two renderer settings that choose between "recommend" and "allow".
- Whether `.NOMIP` files were used by any tool outside the game.
