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
| Toolchain | Visual C++ 6.0 (linker 6.0), static CRT, static D3DX8, DirectX 8 |
| Protection | none (no packer, no disc check wrapper) |

The exe has no debug info and no RTTI. The main naming aids are the strings the engine passes to
its tagged memory allocator and object factory (`cTerrain2`, `cFileCat: File entry list`, ...).

## Documentation

Documentation is maintained separately.

## Layout

- `tools/gtc.py` - extractor for `GAMEDATA.GTC` (format documented in the file header)
- `tools/x86dis.py` - quick capstone-based xref / disassembly helper
- `tools/ghidra_scripts/` - headless Ghidra scripts (function table + decompilation export)

Local-only directories (git-ignored): `iso/` (extracted disc), `extracted/` (unpacked game data),
`ghidra_proj/`, `ghidra_out/`, `notes/`.

## Building

You need your own copy of the game (the repo contains no game data), Python 3, 7-Zip, Git Bash and about
1.5 GB of scratch space.

1. Install LEGO Racers 2 (or unpack the disc as under "Getting started") so that `iso/install/LEGO Racers 2.exe`
   exists in your checkout.
2. `python tools/fetch_toolchain.py` downloads the compilers and SDKs from their original public sources
   (GitHub, archive.org) into `tools/`, and installs a file only if its SHA-256 matches `tools/toolchain.sha256`; It also installs `vs6sp6/cabs/os/system/msvcrt.dll` (just that file, from the VS6 SP6 package on archive.org): the 2001-era msvcrt that `tools/oldlink.py` runs LINK on (its qsort decides ICF survivors and import order). Without it the link fails with a message; `LR2_OLDLINK=0` opts out for experiments (the exe will not match).
   if anything fails to verify it installs nothing. The Processor Pack is not needed: the two libogg objects it
   compiles are committed (`third_party/xiph/ogg/prebuilt/`); `--all` also installs it (from archive.org and a
   Wayback capture of Microsoft's download) for rebuilding them with `-DLR2_LIBOGG_FROM_SOURCE=ON`.
   `--check` re-verifies an existing install, `--from-private PATH` copies from a clone of the private
   racersdecomp/racers2-toolchain mirror instead (fallback if a public source disappears).
3. `source tools/env.sh`, then `tools/cmp.sh` builds the units and compares every function with the original
   (`tools/cmp.sh 0xADDR` prints the instruction diff for one function).

```sh
7z x "LEGO Racers 2.iso" -oiso
python tools/gtc.py extract iso/install extracted
```

## License

LGPL-3.0-only ([`LICENSE`](LICENSE), with the GPL-3.0 text it builds on in [`COPYING`](COPYING)) applies to this
project's own code and tools. `third_party/` keeps its own licenses (for example the xiph libraries are
BSD-style; see the files there). The game, its assets and its original code belong to their owners and are not
included; you need your own copy of the game.
