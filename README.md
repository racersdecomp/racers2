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

[`docs/`](docs/README.md), in two sets. [`docs/spec/`](docs/spec/README.md) is a clean-room-safe
specification of what the game and its data do (file formats, behaviour, interfaces, test oracles);
a clean-side implementer may read it and nothing else in this repository.
[`docs/internal/`](docs/internal/README.md) covers the decompilation: how the compiler was identified,
how VC6 `/O2` code generation can be steered for matching, the verification tooling, and the engine's
internals by address.

## Layout

- `tools/gtc.py` - extractor for `GAMEDATA.GTC` (format documented in the file header)
- `tools/x86dis.py` - quick capstone-based xref / disassembly helper
- `tools/ghidra_scripts/` - headless Ghidra scripts (function table + decompilation export)

Local-only directories (git-ignored): `iso/` (extracted disc), `extracted/` (unpacked game data),
`ghidra_proj/`, `ghidra_out/`, `notes/`.

## Getting started

```sh
7z x "LEGO Racers 2.iso" -oiso
python tools/gtc.py extract iso/install extracted
```
