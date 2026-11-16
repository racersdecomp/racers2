# File formats

Layouts and meanings of the files LEGO Racers 2 (PC, 2001) reads and writes. No game data is
reproduced here, and none is needed to follow the pages. Where a statement was checked against the
data, the check is described so that it can be repeated on one's own copy.

| page | covers |
|---|---|
| [archive.md](archive.md) | the data archive: `FileList.Inf`, `Compress.Inf`, `GameData.gtc`, and the compression scheme |
| [world.md](world.md) | level files (`.WRL`): header, object records, layers |
| [textures.md](textures.md) | `.TGA` as the game uses it, `.MIP`, `.BIF` options, `.IFL` animated textures, bitmap fonts |
| [models.md](models.md) | `.MD2` models (the engine's own `MDLn` format), `.BSB` skeletons, `.BSA` animations, `.BCD` brick grids |
| [audio.md](audio.md) | sound effects, music streams, Ogg Vorbis |
| [other.md](other.md) | localised strings, the settings file, save games, controller recordings |

Registry values, command-line switches and the full list of files the game touches are in
[../interfaces.md](../interfaces.md).

## Conventions

- **Byte order.** Little-endian unless marked otherwise. AIFF sound data is the one big-endian
  format.
- **Offsets and sizes** are hexadecimal and count from the start of the structure being described.
- **Field names** are descriptive words chosen for this specification.
- **Class names** such as `cGeneralStatic` are strings found in the game's data files (world
  records use them as keys). They are observable facts, not names invented by the specification.
- **Tags.** See [../README.md](../README.md#how-each-statement-is-known). Tables carry a "known"
  column: O = OBSERVED, D = DERIVED, C = COMMUNITY, U = UNKNOWN.

## How the formats were checked

On 2026-11-15 a script decoded every file of each type in a retail installation and checked the
layouts for self-consistency: record counts against file sizes, offsets inside the file, magic
values, size formulas. Each page gives the results. A layout that passes such a check is tagged
OBSERVED. The *meaning* of a field is tagged separately, because a consistent layout does not by
itself show what the game does with a value.
