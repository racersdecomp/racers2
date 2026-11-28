# Reproducing the original compiler

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

A matching decompilation is only possible when the compiler is the right one. Even then, the
binary has to show which build of that compiler was used: the service packs of Visual C++ 6.0
changed the optimiser, and a close version gives code that is "nearly the same" and never byte
for byte. This page records how the LEGO Racers 2 toolchain was identified, which versions are
needed, and which flags the game was built with. It does not cover how to obtain the software.

## The target

| | |
|---|---|
| File | `LEGO Racers 2.exe` from the retail disc (install directory) |
| Size | 1,400,832 bytes, sha256 `074899f5e94ecae323f4928b9bfed6d67d7c9414cd625ff506fe3bf4a748f168` |
| PE timestamp | `0x3b77a9d9` = 2001-08-13 10:20:09 UTC |
| Linker version (optional header) | 6.0 |
| Characteristics | `0x10f`: relocations stripped, so the image base 0x400000 is fixed |
| Debug info / RTTI | none / none |

## Identifying the compiler build: the Rich header

Microsoft linkers since the Visual C++ 6.0 era write an undocumented "Rich" header between the
DOS stub and the PE header. It lists, for each tool that produced an object file going into the
link, a *product id*, the tool's *build number* and the *number of objects*. The list is XOR-masked
but trivially decoded (for example with `pefile`'s `parse_rich_header()`).

The table below is the decoded header of the original exe next to the header of our rebuild
(product ids in decimal; names for the ids are the commonly used ones from public Rich-header
tables; ids marked "?" are not identified here).

| product id | meaning | build | objects in the original | objects in our build |
|---|---|---|---|---|
| 11 | VC6 C++ compiler (`Utc12_CPP`) | **8966** | **281** | 287 |
| 10 | VC6 C compiler (`Utc12_C`) | **8966** | **20** | 21 |
| 10 | VC6 C compiler | 8047 | 128 | 128 |
| 11 | VC6 C++ compiler | 8047 | 6 | 6 |
| 11 | VC6 C++ compiler | 8168 | 7 | - |
| 14 | MASM 6.13 | 7299 | 39 | 39 |
| 12 | ? | 7291 | 6 | 1 |
| 28, 29 | pre-release VC7 C / C++ compiler (`Utc13`) | 8830 | 4, 57 | 4, 57 |
| 37 | ? | 8755 | 10 | 10 |
| 19 | ? (import libraries) | 8022, 9049 | 4, 15 | 4 (8022), 12 (8034) |
| 48 | ? | 8943 | 2 | - |
| 1 | imported functions | 0 | 199 | 189 |
| 6 | CVTRES (resources) | 1735 | 1 | - |
| 0 | unmarked objects | 0 | 3 | 3 |

How to read it:

- The game's own code is the 281 C++ objects and 20 C objects with build **8966**. 8966 is the build
  of `C2.DLL`, the optimising back end, in **Visual C++ 6.0 Service Pack 5**. (SP6 would show 9782;
  the Processor Pack back end is 13.00.9044.) The build number in the Rich header is the back end's,
  not the `cl.exe` driver's.
- The rows with other build numbers are prebuilt static libraries: the C runtime (LIBCMT, built by
  Microsoft with an earlier compiler, 8047), MASM-assembled runtime pieces, and the DirectX 8 SDK's
  D3DX8 library, which was built with a pre-release VC7 compiler (8830). Our rebuild links the same
  library objects and reproduces those rows.
- The remaining differences are expected and harmless for code generation: our build has a few more
  game objects (source files are split slightly differently, plus generated stub files), no resource
  object (the icon and dialogs are not part of the source tree), and some import-library rows differ
  because the import libraries come from a different SDK install.

The tool versions that reproduce the 8966 rows:

| file | version |
|---|---|
| `CL.EXE` (driver) | 12.00.8804 |
| `C1.DLL` (C front end) | 12.00.8867 |
| `C1XX.DLL` (C++ front end) | 12.00.8964 |
| `C2.DLL` (back end) | 12.00.8966 |
| `LINK.EXE` | 6.00.8447 |

On the SP5 media the back end ships as `OS\SYSTEM\MSVCEP.DLL`; installed as `VC98\Bin\C2.DLL` it is
the same file (md5 begins `4a52c159`). The project uses a portable VC6 directory with the SP5
`VC98\BIN`, `LIB` and `INCLUDE` files copied over it, plus the DirectX 8.0 SDK headers and
libraries. It does not install the Processor Pack: libogg, the only code built with its back end, is linked from
committed objects (`third_party/xiph/ogg/prebuilt/`, rebuilt by `tools/prebuild_libogg.py`).

## Optimisation and code-generation flags

The flags were identified by measurement. Every candidate flag set was compiled, and every function
was scored with [reccmp](https://github.com/isledecomp/reccmp) against the original. The final sweep
compiled each of the 139 units that still contained near-misses under 37 flag variants (see
[vc6-codegen.md](vc6-codegen.md#build-level-levers-there-are-none)).

| setting | value | evidence |
|---|---|---|
| optimisation | `/O2` | `/O1`, `/Ox` lose 1,497 and 1,772 matched functions respectively |
| scheduling model | default (Pentium, same as `/G5`) | `/G6` loses 1,044 matched functions; `/G5`, `/G4`, `/G3` change nothing |
| frame pointer omission | on (implied by `/O2`) | `/Oy-` loses 1,093 |
| inlining | `/Ob1` or `/Ob2`: indistinguishable on game code | `/Ob0` loses 387 |
| exception handling | **off** (no `/GX`) for game code | `/GX` loses 135; game functions with destructible locals have no EH frames |
| RTTI | off | no RTTI data in the exe |
| struct packing | default (8) | `/Zp1` loses 138 |
| runtime library | static multithreaded (`/MT`, LIBCMT) | `/MD` loses 22; LIBCMT functions are identified in the exe |
| `/Op`, `/Oa`, `/Ow`, `/J` | off | lose 190, 438, 285 and 9 |
| `/Gy`, `/GF`, `/Gf`, `/Zi` / `/Z7`, `/DNDEBUG` | no effect on code | 0 functions changed |
| function-level linking (`/Gy`) | **on**: part of `/O2` (`cmake/lr2_flags.cmake`; until lay5 game code was built `/Ox /Gf`, `/O2` minus `/Gy`) | no effect on code, but decides what the linker folds and what `/OPT:REF` drops: see [COMDAT folding](building.md#comdat-folding) |

Debug information is generated in our build (`/Z7` plus `/debug` at link time) because reccmp needs a
PDB to map functions to source. It does not affect code generation.

Two groups of statically linked third-party code were compiled with their own projects' flags, not
the game's:

| library | identified as | flags |
|---|---|---|
| DirectShow base classes (`strmbase`, DirectX 8.0 SDK sample code) | the SDK's own source | `/O2 /GX /MT` (the SDK's release settings) |
| Ogg Vorbis decoder | libvorbis 1.0rc1 + libogg 1.0rc2 (libogg rc1 and rc2 sources are identical) | `/O2 /MT`; `lsp.c` built with `FLOAT_LOOKUP` defined |

The Vorbis identification was made by compiling every source file of three releases and comparing
each function's bytes with relocations masked: 128 of the 151 functions of size 20 bytes or more in
the library's address range were byte-identical with 1.0rc1, against 90 for rc2 and 76 for beta4.
The release date of rc2 is the exe's link date, which also argues against rc2 for libvorbis. One
local edit was needed: the game's `lsp.c` used the `FLOAT_LOOKUP` variant, which upstream rc1
disables with `#undef`.

## Library code identified by pattern matching

Code from prebuilt libraries is not decompiled. It is located by byte patterns:
`tools/libmatch.py` turns every function of every object in LIBCMT, d3dx8, dinput8, dsound, dxerr8 and
dxguid into a pattern with its relocated bytes masked, and searches the exe's `.text` for it. Counts
as identified at the time of writing:

| library | exact | near | ambiguous / inferred |
|---|---|---|---|
| LIBCMT (VC6 C runtime) | 455 | 10 | - |
| d3dx8 | 118 | - | 5 |
| dinput8 | 3 | - | - |
| strmbase (DirectShow base classes) | 249 | 8 | 11 |
| libvorbis 1.0rc1 | 157 | 1 | - |
| libogg 1.0rc2 | 16 | 7 | - |

"near" means that the exe's code differs slightly from the library's, but callers or fuzzy matching
pin the name. These are mostly the heap functions: the exe's CRT appears to be from a later service
pack than the LIBCMT the patterns were taken from.

## What this rules out

Once the compiler and flags are fixed, every remaining difference between our code and the original
comes from the *source*: its shape, declaration order, types and inline helpers. The project treats
"it must be the compiler version" as an invalid explanation for a diff. Notably:

- No per-file flag differences were found for game code. The 164 functions whose remaining diff was
  pure scheduling are spread over 93 units (at most 8 in one unit), which is not the pattern
  per-unit build options would leave.
- One lead remains open. Three methods of one class in the joystick unit have `ebp` frames in the
  original while their siblings do not, and `#pragma optimize("y", off)` reproduces two of them
  exactly. Nothing else points to a pragma, and what in the source turned frame-pointer omission off
  for exactly these functions is unknown. See [vc6-codegen.md](vc6-codegen.md#what-remains-unsteerable).
