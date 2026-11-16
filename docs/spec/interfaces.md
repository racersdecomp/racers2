# External interfaces

Everything through which the game meets the outside world: its command line, the registry, the
files it reads and writes, the named system objects it creates, and the data-source setting.

## Command line

Switch names are visible as strings in the executable [OBSERVED]; their effects are DERIVED unless
marked.

**Matching rules** [DERIVED; verify: run with variants such as upper case, or a switch embedded in
a longer word]:

- The command line is compared case-insensitively. A switch is *present* if its name occurs
  anywhere in the first 255 characters of the command line, as a plain substring: no word
  boundary is required.
- A switch's *text value* is what follows the name: one optional space is skipped, then characters
  up to the next space or quote. Text in double quotes may contain spaces; the quotes are not part
  of the value.
- A *number* value is the first run of decimal digits in the text value (so `/width=800` and
  `/width 800` both give 800); no digits gives 0.

| switch | value | effect |
|---|---|---|
| `/width`, `/height`, `/bpp`, `/hz` | number | display mode: width, height, colour depth, refresh rate |
| `/device` | number | which graphics adapter to use |
| `/windowed` | - | run in a window instead of full screen |
| `/windowx`, `/windowy` | number | window position |
| `/wireframe` | - | draw everything in wireframe |
| `/options` | - | open the rendering-options dialog (backed by the registry, below) |
| `/highqualitysound`, `/lowqualitysound` | - | choose the sound output quality mode (see [behaviour/audio.md](behaviour/audio.md)) |
| `/nosfx` | - | sound effects off |
| `/nomusic` | - | music off |
| `/levelname` | text | load the named world file instead of the one the game chooses ([formats/world.md](formats/world.md)) |
| `/track` | number | track number for the race |
| `/racers` | number | number of racers |
| `/cars` | number | number of cars; only 4, 6 or 8 are accepted, otherwise a value from the settings applies |
| `/startpos` | text | start from the named start-position object of the world instead of the default |
| `/foyer` | - | go straight to the hub area |
| `/explore` | - | go straight to the hub area in its free-exploration form |
| `/script` | text | in a bonus game, run the named cut-scene script |
| `/overdraw` | - | sets a renderer debugging flag [UNKNOWN: its visible effect] |
| `/savecontroldata`, `/loadcontroldata` | - | record the controllers' inputs to, or play them back from, `ControlData.dat` ([formats/other.md](formats/other.md)) |
| `/backlevel` | - | change the working directory to its parent before anything is loaded |

## Registry

Values are read with the standard registry API. [DERIVED for which values are read; OBSERVED for
`CDpath`, `moviespath` and `Language`, which the installer writes.]

| key | value | type | meaning |
|---|---|---|---|
| `HKLM\SOFTWARE\LEGO media\games\LEGO Racers 2` | `CDpath` | string | root of the game disc |
| same | `moviespath` | string | directory that holds `game data\movies` and `game data\music` |
| `HKCU\SOFTWARE\LEGO media\games\LEGO Racers 2` | `Language` | DWORD 0-8 | which of the nine string files is used ([formats/other.md](formats/other.md)) |
| `HKLM\Software\Attention To Detail\Rendering Options` | `Dithering`, `AntiAliasing`, `WriteOnlyVBs`, `LargeVBs`, `HardwareTransformAndLighting`, `NVidia`, `VSync`, `TripleBuffer` | DWORD flags | rendering options, edited by the options dialog |

## Files

Paths are relative to the install directory unless marked. [DERIVED unless marked; verify: trace
file opens during a session.]

| file | access | notes |
|---|---|---|
| `FileList.Inf`, `Compress.Inf`, `GameData.gtc` | read | the archive ([formats/archive.md](formats/archive.md)) [OBSERVED: installed files] |
| everything under `Game Data\...` | read, through the archive | all models, textures, worlds, sounds, strings, scripts |
| `<moviespath>game data\movies\*.mpg` | read, directly | MPEG-1 movies: three splash movies at start-up, others per world [OBSERVED: seven `.mpg` files on the disc] |
| `<moviespath>game data\music\<theme>.<n>` | read, directly | music streams ([formats/audio.md](formats/audio.md)) |
| `<CDpath>language\export.Swe` | existence only | the disc check ([behaviour/boot.md](behaviour/boot.md)) [OBSERVED: the file exists on the disc] |
| `<user directory>\...\LR2.cfg` | read, write | display mode ([formats/other.md](formats/other.md)) |
| `<user directory>\Saved Games\GameSave` | read, write | settings and progress ([formats/other.md](formats/other.md)) |
| `ControlData.dat` | read or write | only with the recording switches |
| screenshots | write | the F10 key takes a screenshot [UNKNOWN: file name and format] |
| `<name>.MIP`, `<name>.NOMIP` | write | only when a `.MIP` is missing and is built from a `.TGA` (loose-files mode) ([formats/textures.md](formats/textures.md)) |

The user directory is `<My Documents>\Games\LEGO Racers 2`.

## Named system objects

| object | name | behaviour | known |
|---|---|---|---|
| window class | `Saracen II` | the game's main window | O (visible to any window-inspection tool) |
| mutex | `Saracen II` | single-instance guard: a second launch brings the first instance's window to the front and exits | D (verify: launch twice) |
| mutex | `ATDControlInterfacePollMutex` | taken by the input poll on every sample ([behaviour/input.md](behaviour/input.md)) | O: two instances running at once contend for it |

## The data-source setting

The game's file layer has a data-source setting with four values [DERIVED, except where marked]:

| value | behaviour |
|---|---|
| 0 | **loose files**: every path is opened as a plain file relative to the install directory; the archive is not used |
| 1 | **archive builder**: files are read loose (presumably; not traced), and each file read is appended to a new uncompressed image `GameData.Dat` (padded to a multiple of 0x800 bytes with the byte 0xC7) and recorded in a new `FileList.Inf` |
| 2, 3 | **archive**: files are served from the archive ([formats/archive.md](formats/archive.md)) |

The retail executable has the value fixed at 3; it is not exposed as a switch or registry value.
[COMMUNITY: Rock Raiders United topic 5293 documents a byte patch that changes the constant to 0,
calling the result "developer mode"; the game then runs from an extracted `Game Data` tree and
needs no disc. Values 1 and 2 are described there as "hybrid" modes.] Nothing in the game writes
`Compress.Inf` or `GameData.gtc`; they were presumably made by an offline tool from the image that
mode 1 writes. [DERIVED; verify: nothing writes them in any mode.]

A second, separate development flag is clear in the retail game. When set, it opens an extra
editor window and stops the redirection of the uncompressed image name to `GameData.gtc`.
[DERIVED; no black-box check known, since the retail game offers no way to set it.]
