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

With your own copy of the game, `tools/build.py` builds a `LEGORacers2.exe` identical to the original (1,400,832
bytes, SHA-256 `074899f5e94ecae323f4928b9bfed6d67d7c9414cd625ff506fe3bf4a748f168`). See [Building](#building).

- The icons and the `/options` dialog (the exe's `.rsrc` section) are copied from your exe at build time; they are not
  in this repository. The original's link timestamp is written into the header.
- Two libogg objects are committed prebuilt (`third_party/xiph/ogg/prebuilt/`) instead of compiled.
- Code that the original linker discarded is represented by stand-ins (marked `STAND-IN`), fitted so that the output
  matches. They are filler or reconstruction, not evidence about the original.
- Some names are guesses (see [Reading the source](#reading-the-source)).

`tools/cmp.sh` also compares the build function by function, using reccmp. On a fresh clone it reports
`5043 functions are aligned`. With the maintainers' local function list, which is not in the repository, the same build
reports 6067: the other 1,024 are compiler-generated (such as static initialisers and thunks) and cannot be paired
without that list. Without it, reccmp also shows the CRT's `__cinit` and some vtables below 100%, although the bytes
are identical.

Function counts, which count different things (the last two need the maintainers' local files):

- **5,043**: functions reccmp compares on a fresh clone, library code included. 5,042 are at 100% (the other is
  `__cinit`).
- **6,069**: functions reccmp counts with the list, library code included. It compares **6,067** of them, all at 100%.
- **5,500**: the maintainers' set of game functions (library code and thunks left out). reccmp compares 5,295 of them,
  all at 100%. The other 205 have no reccmp entry of their own; only the identical exe covers them.

`python tools/exe_score.py` prints a whole-exe scoreboard for a current build. Without the maintainers' list it prints
a reduced one (file, headers, imports, resources, `.bss` size).

## Building

You need your own copy of the game (this repository has no game data), Windows, Python 3.11 or newer, Git for Windows,
7-Zip, an internet connection for the first run and about 1.5 GB of disk space.

In your checkout, from cmd, PowerShell or Git Bash, give one of: the disc image, the disc drive or folder, or the game's
exe.

```sh
python tools/build.py "path/to/LEGO Racers 2.iso"
```

It prints `IDENTICAL to the original` and exits with 0 when `build-exe/nodebug/LEGORacers2.exe` matches. It does all of
this itself, and can be run again after a failure:

1. Copies the original exe to `iso/install/`, after checking its size and SHA-256.
2. Downloads the compilers and SDKs from public sources (GitHub, archive.org) into `tools/`
   (`tools/fetch_toolchain.py`; nothing is installed unless every SHA-256 matches `tools/toolchain.sha256`).
3. Creates `.venv` from `requirements.txt`.
4. Builds and compares (`tools/cmp.sh`, no object cache) on a temporary `subst` drive.
5. Links again without `/debug`, as the original was linked, and checks the SHA-256.

Use `build.py` to get the identical exe. The compiler orders a few functions by the lengths of its paths, so the plain
steps below give an identical exe only at some checkout paths. `build.py` avoids this with its `subst` drive, except in
a git worktree, which it builds in place.

### Working on the code

After one run of `build.py`, in Git Bash:

```sh
source tools/env.sh
tools/cmp.sh              # build into build/ and compare every function
tools/cmp.sh 0xADDR       # instruction diff for one function
python tools/liblink.py --nodebug build   # link without /debug, into build/nodebug/
```

`build/LEGORacers2.exe` is linked with `/debug` (reccmp needs the PDB), so it is not the identical one. More in
`tools/README.md`.

## Source layout

- `src/Game Code/<folder>/` - the game itself, grouped by area (AI, Bonus Games, Bricks, Car Builder, Effects,
  Foyer, Front End, Game Objects, Weapons, ...). File and folder names follow the original where they are
  known (from the PS2 release's build); the rest are invented in the same style.
- `src/Engine/` - the engine libraries (Animation, Collision, Core, Direct3D, Input, Physics, Render, Sound,
  Terrain, Windows, ...), laid out the same way.
- `third_party/` - bundled libraries under their own licenses (xiph, and others).
- `tools/` - build, compare and analysis scripts (index in `tools/README.md`); `tools/attic/gtc.py` extracts
  `GAMEDATA.GTC` (not needed to build).
- `hook/` - a small DLL harness used for runtime checks.

## Reading the source

Every function carries `// FUNCTION: LEGORACERS2 0xADDR` (`// STUB:` for a placeholder), and globals carry
`// GLOBAL:`. Comments mark places where the code is a best guess or exists to reproduce the original bytes:

- `STAND-IN` - stands in for original code the linker discarded; a filler or a reconstruction fitted to the output,
  with an invented name. It is not evidence about the original.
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
