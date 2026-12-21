# LEGO Racers 2 decompilation

Work-in-progress reverse engineering of **LEGO Racers 2** (PC, Attention To Detail, 2001), in the
style of [isledecomp/isle](https://github.com/isledecomp/isle) and
[isledecomp/racers](https://github.com/isledecomp/racers).

No original game code or assets are included. You need your own copy of the game disc.

## Target

| | |
|---|---|
| File | `install\LEGO Racers 2.exe` from the retail disc |
| Size | 1,400,832 bytes |
| Link timestamp | 2001-08-13 10:20:09 UTC |
| Toolchain | Visual C++ 6.0 SP5 (linker 6.0), static CRT, static D3DX8, DirectX 8 |
| Protection | none (no packer, no disc check wrapper) |

The exe has no debug info and no RTTI. The main naming aids are the strings the engine passes to
its tagged memory allocator and object factory (`cTerrain2`, `cFileCat: File entry list`, ...), and
the names the PS2 release of the game carries.

## Status

- **All 6,069 game functions are byte-exact** against the retail exe (milestone 2026-12-20).
- The rest of the exe is being brought to the same standard. Measured against the original, our build
  already has:
  - all 445 virtual-function tables identical, slot for slot, and every slot pointing at the right function;
  - every text string of the original present, and the 5 embedded resources identical;
  - the import table, and the object counts per section, equal to the original;
  - the `.rdata`, `.data` and `.bss` sections, whose variables are mostly paired with the original's and
    carry identical starting contents (about 99% of paired globals), with uninitialised variables in the
    original order.
- In progress: placing every function and variable at its original address. Function bytes are identical, but
  they do not yet all sit at the original address, so the whole-exe code-placement score is still low.
- `python tools/exe_score.py` prints the whole-exe scoreboard for a current build (needs `unicorn`, installed by
  `requirements.txt`). Without the maintainers' local Ghidra export (`ghidra_out2/functions.csv`) it prints a
  reduced scoreboard (file, headers, imports, resources, `.bss` size) and skips the pairing-based sections.
  Build first (`tools/cmp.sh`); `exe_score.py` then makes the retail-size `--nodebug` link itself (when stale) and
  measures the whole-file figures on it, so `liblink.py --nodebug` need not be run beforehand.

## Building

You need your own copy of the game (the repo contains no game data), Windows, Python 3, 7-Zip, Git Bash and
about 1.5 GB of scratch space. Anything beyond the steps below is described in `tools/README.md`.

1. Install LEGO Racers 2 (or unpack the disc as shown below) so that `iso/install/LEGO Racers 2.exe`
   exists in your checkout.
2. `python tools/fetch_toolchain.py` downloads the compilers and SDKs from their original public sources
   (GitHub, archive.org) into `tools/`, and installs a file only if its SHA-256 matches `tools/toolchain.sha256`; if anything fails to verify it installs nothing.
   It also installs `vs6sp6/cabs/os/system/msvcrt.dll` (just that file, from the VS6 SP6 package on archive.org): the
   2001-era msvcrt that `tools/oldlink.py` runs LINK on (its qsort decides ICF survivors and import order). Without it
   the link fails with a message; `LR2_OLDLINK=0` opts out for experiments (the exe will not match).
   The Processor Pack is not needed: the two libogg objects it
   compiles are committed (`third_party/xiph/ogg/prebuilt/`); `--all` also installs it (from archive.org and a
   Wayback capture of Microsoft's download) for rebuilding them with `-DLR2_LIBOGG_FROM_SOURCE=ON`.
   `--check` re-verifies an existing install.
3. Create the Python environment (`tools/env.sh` puts `.venv/Scripts` on PATH, so use that exact name):

```sh
python -m venv .venv
.venv/Scripts/python -m pip install -r requirements.txt   # reccmp, cmake, capstone, pefile, unicorn
```

4. `source tools/env.sh`, then:

```sh
tools/cmp.sh              # build everything and compare every function with the original
tools/cmp.sh 0xADDR       # print the instruction diff for one function
```

`tools/cmp.sh` needs `reccmp-user.yml` (git-ignored; the path of the original exe for reccmp) and writes it itself
from `iso/install/LEGO Racers 2.exe` on first use. If your copy of the game is elsewhere, run
`python tools/make_reccmp_user.py "<path>/LEGO Racers 2.exe"` first (or set `LR2_GAME_EXE`).

The built exe is `build/LEGORacers2.exe`. The default build is linked with `/debug` (reccmp needs the PDB), so it is a
few bytes larger than the retail exe (1,400,893 vs 1,400,832) and its headers differ. The retail-shaped link, without
`/debug` as the original was made, is `python tools/liblink.py --nodebug build`, which writes
`build/nodebug/LEGORacers2.exe` (`tools/exe_score.py` uses it for its whole-file figures).

To unpack the disc:

```sh
7z x "LEGO Racers 2.iso" -oiso
python tools/gtc.py extract iso/install extracted
```

## Source layout

- `src/Game Code/<folder>/` - the game itself, grouped by area (AI, Bonus Games, Bricks, Car Builder, Effects,
  Foyer, Front End, Game Objects, Weapons, ...). File and folder names follow the original where they are
  known (from the PS2 release's build); the rest are invented in the same style.
- `src/Engine/` - the engine libraries (Animation, Collision, Core, Direct3D, Input, Physics, Render, Sound,
  Terrain, Windows, ...), laid out the same way.
- `third_party/` - bundled libraries under their own licenses (xiph, and others).
- `tools/` - build, compare and analysis scripts (index in `tools/README.md`); `tools/gtc.py` extracts
  `GAMEDATA.GTC`.
- `hook/` - a small DLL harness used for runtime checks.

## Reading the source

Every function carries `// FUNCTION: LEGORACERS2 0xADDR` (`// STUB:` for a placeholder), and globals carry
`// GLOBAL:`. Comments mark places where the code is a best guess or exists to reproduce the original bytes:

- `STAND-IN` - stands in for original code the linker discarded; its place comes from import, header or
  layout evidence, its name and body are invented.
- `match-only` - a construct kept only because it reproduces the original bytes, not because the author
  would have written it.
- `*-PAD` (`DEAD-DEBUG-PAD`, `INLINE-PAD`, `LIB-PULL-PAD`, `TEMP-HEADER-PAD`, ...) - a placeholder that
  reproduces layout or code size. `DEAD-DEBUG-PAD` stands in for debug code that was probably compiled out;
  `LIB-PULL-PAD` pulls an engine-library object into the link; `TEMP-HEADER-PAD` is scaffolding until the
  real header declaration is known.
- `UNSURE-FORM` - the code shape was chosen because it matches; the author's spelling may differ.
- `UNSURE-INIT` - an initialiser (often declare, then assign) whose exact form is a guess.
- `UNSURE-NAME` - a name chosen from layout or behaviour, not evidenced.
- `UNSURE-REF` - a reference local (`T& x = obj->m_field`) that may have been spelled otherwise.
- `UNSURE-SIG` / `PS2-DECL` - a signature, or a declaration seen only in the PS2 release, with no PC body.
- `UNSURE-PAREN`, `DOUBLE-PAREN` - extra parenthesis layers on x87 expressions that affect code generation,
  probably a macro in the original.
- `DOUBLE-AUTHOR` - a `double` local used where the author's type is uncertain.
- `HELPER-FIT` - a file-local helper whose boundaries were chosen to fit.
- `ORIGINAL-INLINE-DEPTH` - inline depth that the original evidences (not a match device).

## Contributing

See [`CONTRIBUTING.md`](CONTRIBUTING.md) for the workflow, conventions and matching notes.

## License

LGPL-3.0-or-later (GNU Lesser General Public License v3.0 or any later version; [`LICENSE`](LICENSE), with the GPL-3.0 text it builds on in [`COPYING`](COPYING)) applies to this
project's own code and tools. `third_party/` keeps its own licenses (for example the xiph libraries are
BSD-style; see the files there). The game, its assets and its original code belong to their owners and are not
included; you need your own copy of the game.
