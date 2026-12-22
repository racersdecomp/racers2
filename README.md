# LEGO Racers 2 decompilation

A byte-matching decompilation of **LEGO Racers 2** (PC, Attention To Detail, 2001), in the style of
[isledecomp/isle](https://github.com/isledecomp/isle) and [isledecomp/racers](https://github.com/isledecomp/racers).
With your own copy of the game, it builds an executable identical to the original. Work continues on names,
readability and replacing stand-ins.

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

`tools/cmp.sh` also compares the build function by function: 6,067 functions, library code included, all at 100%.

## Building

`tools/build.py` builds the exe on Windows, or on Linux with Wine. Either way you need your own copy of the game (this
repository has no game data) and an internet connection for the first run. Give it one of: the disc image, the disc
drive or folder, or the game's exe.

### Windows

Requirements: Python 3.11 or newer, Git for Windows, 7-Zip and about 1.5 GB of disk space.

In your checkout, from cmd, PowerShell or Git Bash:

```sh
python tools/build.py "path/to/LEGO Racers 2.iso"
```

### Linux (Wine)

Requirements: an x86-64 system, Wine with 32-bit support (`wine` and `wineserver` on `PATH`), Git, bash, Python 3.11 or
newer and about 2 GB of disk space, plus temporary space while the first run unpacks the toolchain. 7-Zip and a Windows
Python are downloaded into `tools/winehost/`; you don't install them yourself. Tried on Debian 13 with Wine 10.0
(32-bit only).

In your checkout:

```sh
python3 tools/build.py "path/to/LEGO Racers 2.exe"
```

The exe and folder forms have been tried on Linux; the disc image form has not.

The Windows programs (the VC6 toolchain, and a 32-bit Python, CMake and reccmp) run under Wine, with each checkout
mapped to drive `X:` of its own Wine prefix (`tools/winehost.py`). Git worktrees can build at the same time (tried with
two); each has its own prefix, about 0.65 GB.

### What build.py does

It prints `IDENTICAL to the original` and exits with 0 when `build-exe/nodebug/LEGORacers2.exe` matches. It does all of
this itself, and can be run again after a failure:

1. Copies the original exe to `iso/install/`, after checking its size and SHA-256.
2. Downloads the compilers and SDKs from public sources (GitHub, archive.org) into `tools/`
   (`tools/fetch_toolchain.py`; nothing is installed unless every SHA-256 matches `tools/toolchain.sha256`).
3. Creates `.venv` from `requirements.txt` (on Linux, `tools/requirements-wine.txt`).
4. Builds and compares (`tools/cmp.sh`, no object cache).
5. Links again without `/debug`, as the original was linked, and checks the SHA-256.

Use `build.py` to get the identical exe. The compiler orders a few functions by the lengths of its paths. On Linux
every checkout is built as `X:\`. On Windows `build.py` uses a temporary `subst` drive for this, except in a git
worktree, which it builds in place; the plain steps below give an identical exe only at some checkout paths.

`tools/check.sh` is the check to run before pushing: the identical exe, and every function at 100%. Run it from Git Bash
on Windows or a shell on Linux, after one run of `build.py`.

### Working on the code

After one run of `build.py`, in Git Bash (Windows) or bash (Linux):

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
