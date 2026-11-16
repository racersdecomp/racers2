# Other file formats

Smaller formats read or written by the game. Little-endian unless marked otherwise. These
descriptions come from the decompiled readers, whose addresses are given. None of these formats
has been round-tripped with a separate tool.

## Sound effects (`.vag` names, `.aif` / `.wav` data)

- **Names.** Sound names in the game data end in `.vag`. The sound manager rewrites them to lower
  case with the extension `.aif` before loading (0x4b09b0) [inferred: `.vag` names are left over
  from the PlayStation version's format].
- **Loader.** The loader (0x502fc0) accepts two containers:
  - **RIFF/WAVE.** A `fmt ` chunk of at least 0x0E bytes and a `data` chunk; chunks are padded to
    even sizes.
  - **AIFF (`FORM`), big-endian.** `COMM` and `SSND` chunks, **mono, 8- or 16-bit only**. The sample
    rate is decoded from the 80-bit extended float in `COMM` with an integer shortcut: the top 16 bits
    of the mantissa, shifted by the exponent's low bits. Samples are converted to the PC
    representation: 8-bit samples have their sign bit flipped (`^ 0x80`), 16-bit samples are
    byte-swapped.

## Music streams

- **Location.** Music is read from `<movies path>game data\music\<name>.<n>`. The movies path is a
  registry value (below). `<name>` is one of a fixed set of themes, and `<n>` is a track number. The
  path is built at 0x40a290, and the `/nomusic` switch disables music.
- **Format.** Despite the extension, each file is a **RIFF/WAVE file with Microsoft ADPCM** data:
  4 bits per sample, 1 or 2 channels, at most 7 coefficient pairs. The `fmt `, `fact` and `data`
  chunks are recognised (0x4f14e0); the decoder is at 0x4f1d70.
- **Playback.** The streams are opened with plain Win32 file calls, so they bypass the archive. A
  worker thread decodes into a streaming DirectSound buffer.
- **Fallback.** Without the streamed files, music falls back to CD audio through MCI (`cdaudio`).

## Ogg Vorbis

The only Ogg Vorbis user is one streaming player (0x4f2110). It reads the file in 0x1000-byte pieces
and decodes it with the stock libvorbis 1.0rc1 into a 16-bit PCM DirectSound buffer
([../toolchain/compiler.md](../toolchain/compiler.md)). The source tree calls it the *commentary*
player [inferred from the sound manager's queue that drives it]. Which files it plays has not been
traced.

## Localised strings (`Lego Strings.<language>`)

`Game Data\Text\Lego Strings.<ext>`, where `<ext>` is one of nine three-letter language codes chosen
by a registry value. Reader: 0x4b75c0 and 0x4b77b0.

| offset | size | meaning |
|---|---|---|
| 0x00 | 4 | int32 *N* |
| 0x04 | (*N* + 2) × 4 | skipped |
| next | 4 | int32 *M*: number of strings |
| next | *M* × 0x10 | records: a NUL-terminated ASCII key in the first 12 bytes; the last 4 bytes are an int32 byte offset, relative to that int32 itself, of the string |
| ... | - | UTF-16LE strings |

Records are looked up by binary search on the key (`strcmp`). A miss returns the text
"Not A String".

## Settings file `LR2.cfg`

16 bytes in the user directory (0x49b5d0 read, 0x49b780 write):

| offset | size | meaning |
|---|---|---|
| 0x00 | 4 | magic 0xC0F1C0F1 |
| 0x04 | 4 | display width |
| 0x08 | 4 | display height |
| 0x0C | 4 | bits per pixel |

## Save game `Saved Games\GameSave`

Exactly 0x9DF0 bytes (written at 0x429400, read at 0x428540 and 0x4285a0):

| offset | size | meaning |
|---|---|---|
| 0x0000 | 0x7FB8 | settings block; dword 0xF00CF00C at 0x7FB4 |
| 0x7FB8 | 4 | checksum over bytes 0x0000-0x7FB7 |
| 0x7FBC | 0x1E30 | progress block; dword 0xB00BFACE at its offset 0x1E2C |
| 0x9DEC | 4 | checksum over the progress block |

Checksum (0x428620): the sum of `p[i] × p[i + 1]` over the block's bytes. The exact width and
signedness of the terms has not been checked.

## Controller recordings `ControlData.dat`

Written and read with the `/savecontroldata` and `/loadcontroldata` switches (0x4b90b0,
0x4b9190). Header: four int32, {0x12344321, 1, number of controller records, last frame + 1}. Then,
per record, an int32 flag; if the flag is 1, a 0x10000-byte input history follows [inferred:
recorded inputs for replays or debugging].

## Registry values

| key | values |
|---|---|
| `HKLM\SOFTWARE\LEGO media\games\LEGO Racers 2` | `CDpath`, `moviespath` (strings) |
| `HKCU\SOFTWARE\LEGO media\games\LEGO Racers 2` | `Language` (DWORD 0-8) |
| `HKLM\Software\Attention To Detail\Rendering Options` | DWORD flags `Dithering`, `AntiAliasing`, `WriteOnlyVBs`, `LargeVBs`, `HardwareTransformAndLighting`, `NVidia`, `VSync`, `TripleBuffer` |

**Disc check.** The disc check (0x40a6d0) requires `<CDpath>language\export.Swe` to exist on a drive
that Windows reports as a CD-ROM drive. The file's contents are not read.

## Text configuration files

Several plain-text tables (the unique-brick lists, character part lists, HUD layout files, scripts in
the hub area) are parsed by hand-written readers with `#` comments. They are not documented yet.

## Open questions

- The skipped *N* + 2 dwords at the start of the string file.
- The exact checksum arithmetic of the save file.
- What the Ogg Vorbis player plays.
