# File formats

Specifications of the file formats of LEGO Racers 2 (PC, 2001), derived from the decompiled code
that reads them. They describe layouts and behaviour only. No game data is reproduced here, and
none is needed to follow them.

| page | covers |
|---|---|
| [gtc.md](gtc.md) | the data archive: `FileList.Inf`, `Compress.Inf`, `GameData.gtc`, and the LZ compression scheme |
| [world.md](world.md) | level files (`.WRL`: `RC2W` header, `OBMG` object records, layers) |
| [textures.md](textures.md) | `.TGA` as the game reads it, `.MIP` (TGA with mip levels and an `AIF1` block), `.BIF` options, `.IFL` animated textures, bitmap fonts |
| [models.md](models.md) | `.MD2` models (the engine's own `MDLn` format), `.BSB` skeletons, `.BSA` animations, `.BCD` brick grids |
| [other.md](other.md) | sounds, music streams, Ogg Vorbis, localised strings, settings and save files, controller recordings, registry values |

## Conventions

- **Byte order.** All multi-byte values are little-endian unless marked otherwise. AIFF sound data is
  the one big-endian format.
- **Offsets and sizes** are hexadecimal.
- **Unknown fields** are listed as "unknown" with their size. A meaning given in brackets
  "[inferred: ...]" is a guess from how the code uses the field, not something the code states.
- **Names.** Field and structure names (`sObjectDesc`, `sName24`, ...) are the decompilation's
  names. Most are descriptive guesses; see [../README.md](../README.md#naming).
- **Code addresses** (0x4a2a30 and so on) are the virtual addresses of the reading functions in the
  original executable (image base 0x400000). Look a function up in the source tree with
  `grep "0x4a2a30" src/`.

## How reliable the specifications are

The archive format is the most solid. Its reader and decompressor are byte-identical with the
original, and the project's extractor (`tools/gtc.py`) unpacks the whole retail archive with them.
The world format was checked by a parser against the shipped levels. The texture, model and smaller
formats are taken from reader functions. Some of those are not yet byte-identical, and the
differences have been judged harmless to behaviour, but they have not been round-tripped against the
data with an independent tool.
