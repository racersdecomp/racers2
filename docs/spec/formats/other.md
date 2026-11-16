# Other file formats

Smaller formats read or written by the game. Little-endian throughout. The **user directory** is
`<My Documents>\Games\LEGO Racers 2`, created on demand. [DERIVED; verify: look for it after the
first run.] Verify for the other DERIVED statements unless noted: inspect the file the game writes,
or change a file in loose-files mode and watch the effect.

## Localised strings (`Lego Strings.<ext>`)

`Game Data\Text\Lego Strings.<ext>`, where `<ext>` is one of nine three-letter language codes: AME,
BRI, DAN, DUT, FRE, GER, ITA, SPA, SWE. [OBSERVED: these nine files are in the retail archive.]
The registry value `Language` (0-8) selects one ([../interfaces.md](../interfaces.md)). [DERIVED]

| offset | size | meaning | known |
|---|---|---|---|
| 0x00 | 4 | int32 *N* | O (80 to 97 in the shipped files) |
| 0x04 | (*N* + 2) × 4 | a table of unknown meaning; not needed for lookup | O (layout); U (meaning) |
| next | 4 | int32 *M*: number of strings | O (964 in every shipped language) |
| next | *M* × 0x10 | records: an ASCII key, NUL-terminated, in the first 12 bytes; the last 4 bytes are an int32 byte offset of the string, relative to the position of that int32 | O |
| ... | - | the strings, UTF-16LE, NUL-terminated | D |

Checked on a retail copy [OBSERVED]: in all nine files every record's offset points inside the file.
The records are **not** sorted by key.

Lookup [DERIVED; verify: change a key in a rebuilt archive and see which text the game shows]:

- by **key**: exact, case-sensitive comparison of the NUL-terminated keys (byte order);
- by **index**: the record's position in the file, 0 to *M* − 1;
- a key or index that does not exist yields a fixed placeholder text rather than an error.

## Settings file `LR2.cfg`

16 bytes, in a folder under the user directory. [DERIVED]

| offset | size | meaning | known |
|---|---|---|---|
| 0x00 | 4 | magic 0xC0F1C0F1 | D |
| 0x04 | 4 | display width | D |
| 0x08 | 4 | display height | D |
| 0x0C | 4 | bits per pixel | D |

Verify: change the display mode in the game and compare the file before and after.

## Save game `Saved Games\GameSave`

Exactly 0x9DF0 bytes, in the user directory. [DERIVED; verify: inspect a save written by the game.]

| offset | size | meaning | known |
|---|---|---|---|
| 0x0000 | 0x7FB8 | settings block; its last dword (at 0x7FB4) is the magic 0xF00CF00C | D |
| 0x7FB8 | 4 | checksum of bytes 0x0000-0x7FB7 | D |
| 0x7FBC | 0x1E30 | progress block; its last dword (at its offset 0x1E2C) is the magic 0xB00BFACE | D |
| 0x9DEC | 4 | checksum of the progress block | D |

**Checksum** of a block of *n* bytes *b*₀ … *b*ₙ₋₁, read as unsigned bytes:

  checksum = Σ (*i* = 0 … *n* − 2) *b*ᵢ · *b*ᵢ₊₁, as a 32-bit integer.

For these block sizes the sum cannot overflow. A block whose magic or checksum does not match is
rejected. [DERIVED; verify: compute the formula over a save the game wrote and compare it with the
stored value; then corrupt one byte and see the save rejected.]

## Controller recordings `ControlData.dat`

Written with `/savecontroldata` and read back with `/loadcontroldata`
([../interfaces.md](../interfaces.md)). [DERIVED]

| part | layout | known |
|---|---|---|
| header | four int32: 0x12344321, 1, number of controller records, last frame + 1 | D |
| per controller record | int32 flag; if the flag is 1, a 0x10000-byte input history follows | D |

The histories are the recorded per-frame control states of each controller (see
[../behaviour/input.md](../behaviour/input.md)), presumably for replays or debugging. [UNKNOWN:
the layout of one history entry.] Verify: record a race with the switch and replay it.

## Text configuration files

The archive holds 232 `.txt` files [OBSERVED from the catalogue paths]: scripts per world under
`Game Data\Scripts` (most of them), brick lists under `Game Data\Objects\Bricks`, HUD position
files under `Game Data\HUD\Positions`, and head and body part lists for the characters. They are
plain text with `#` comments [DERIVED]. Their grammars are not yet specified. [UNKNOWN]

Also in the archive: 46 `.ccd` files under `Game Data\Car Builder\<world>` (perhaps prebuilt car
designs) and 9 `.tdf` files under `Game Data\Editor Gen\Terrain\...`, next to per-terrain occlusion
data files. [OBSERVED for the paths; UNKNOWN for the formats.]

## Open questions

- The table of *N* + 2 dwords at the start of the string files. [UNKNOWN]
- The layout of an input-history entry. [UNKNOWN]
