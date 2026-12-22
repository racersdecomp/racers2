# Vendored Xiph code

The Ogg Vorbis decoder in LEGORacers2.exe is stock Xiph code, byte-compared against the exe.

- libvorbis 1.0rc1 (`vorbis/`): `lib/*.c` and headers, `include/vorbis/codec.h`.
  Source: https://downloads.xiph.org/releases/vorbis/libvorbis-1.0rc1.tar.gz
- libogg 1.0rc2 (`ogg/`): `src/bitwise.c`, `src/framing.c`, `include/ogg/*.h`.
  Source: https://downloads.xiph.org/releases/ogg/libogg-1.0rc2.tar.gz

Licence: the `COPYING` files in both tarballs are the same BSD-style licence (Copyright (c) 2001
Xiphophorus: redistribution with or without modification permitted, retaining the copyright notice,
conditions and disclaimer; no endorsement by Xiph.org). Both copies are kept (`vorbis/COPYING`,
`ogg/COPYING`) along with `AUTHORS`.

Local changes: include placement in `envelope.c` and `lsp.c` (last paragraph), and `vorbis/lib/lsp.c` has `#define FLOAT_LOOKUP` where upstream has
`#undef FLOAT_LOOKUP` (the game's build used the float lookup variant; `lookup.c` is pulled in by
`lsp.c`, so it is not compiled separately).

`vorbis/lib/mapping0.c` ends with a stand-in caller of `bitbuffer.c` that upstream does not have (see the comment there).

Only the files needed by the decoder and the encoder-side code the exe links are vendored
(no vorbisfile, vorbisenc, barkmel, psytune, tone, modes, books). Built as C with `/O2 /MT`
from `CMakeLists.txt` (block marked "Xiph"); `library_annotations.h` maps each function to its
address for reccmp.

`envelope.c` and `lsp.c` include `iir.c` / `lookup.c` after their first caller instead of at the top. The game
most likely compiled the unmodified files with `/YX` (automatic precompiled headers, as in upstream's `win32/vorbis_static.dsp`),
and VC6 then emits those functions after their first caller. We do not use `/YX`: writing the .pch sometimes crashes
the compiler (C1001) in our parallel builds.

## Prebuilt libogg objects (`ogg/prebuilt/`)

`framing.obj` and `bitwise.obj` are `ogg/src/framing.c` and `ogg/src/bitwise.c` (libogg 1.0rc2, unmodified upstream
source, see above) compiled once with the Visual C++ 6.0 Processor Pack back end `c2.dll` 6.0.0.8943.
The original game links libogg built that way (its Rich header has the row (48, 8943) x 2), and no other compiler
reproduces those two objects. With these files in the tree a build needs no Processor Pack:
`cmake/lr2_libs.cmake` gives the two sources the option `/LR2_OBJ=<obj>`, and `tools/pbuild.py` then copies the
object instead of compiling, at the source's place in the link order (every address stays the same).

`-DLR2_LIBOGG_FROM_SOURCE=ON` compiles the two sources again with the Processor Pack back end (needs
`tools/extlibs/pp8943/c2.dll`, or `tools/vs6sp5/PP/x/c2.dll` with a different Rich stamp; see
`tools/fetch_toolchain.py --parts vs6sp5,extlibs/pp8943`). Both ways give a byte-identical exe (checked on
2026-11-28: .text, .data and .rsrc equal, .rdata differs only in the debug-directory timestamp; same link map,
same Rich rows).

### How they were made

`source tools/env.sh`, then the script now archived as `tools/attic/prebuild_libogg.py` (written to run from `tools/`; not run
since it was moved), which wrote `ogg/prebuilt/`. It maps the repository root
to a free drive letter with `subst` for the duration of the build (Z: here), because the `/Z7` S_OBJNAME record
stores the absolute object path, and runs from `Z:\third_party\xiph\ogg`:

```
cl /nologo /W3 /DWIN32 /D_WINDOWS /O2 /Z7 /DNDEBUG -MT /Iinclude /Ob2 /B2<path of PP 8943 c2.dll> /Foprebuilt\framing.obj -c src\framing.c
cl /nologo /W3 /DWIN32 /D_WINDOWS /O2 /Z7 /DNDEBUG -MT /Iinclude /Ob2 /B2<path of PP 8943 c2.dll> /Foprebuilt\bitwise.obj -c src\bitwise.c
```

These are the game's C flags for the RelWithDebInfo build (`CMakeLists.txt`) plus the libogg options from
`cmake/lr2_libs.cmake`; the include directories the full build also passes supply no header these files use.
`INCLUDE` / `LIB` are the VC6 SP5 ones from `tools/env.sh`. The COFF header holds a timestamp, so a rebuild gives
different file hashes but the same code.

| file | SHA-256 |
|---|---|
| cl.exe (VC6 SP5, `tools/msvc600-sp5/VC98/Bin`) | `1bf99f206271ecdbd13da2829192ea2c02e2a44c740b8d72935d5d9cb753b156` |
| c1.dll (same directory) | `0792033fc3d2fec262ff95478c6a9e70a06e836ed55f0a9710200fa06c204754` |
| c2.dll 6.0.0.8943 (`tools/extlibs/pp8943`, Processor Pack MSDN download, Wayback capture 2001-04-16) | `24dce657c10d80da39679ccd03192c00377c1a646794495be8f555eaddd816c3` |
| ogg/src/framing.c | `3a060d58b38c154f308a60fb8344e96de16e9c6f1745ea6f19764d91e61d0150` |
| ogg/src/bitwise.c | `d4706494e3d3b75831959d0011049e90553bc4c210b0c20320a368e5b8cd8aca` |
| ogg/include/ogg/ogg.h | `2c0d02b20940e58019501475290a75e90a383c67a2bd56ab074a0863409a5a24` |
| ogg/include/ogg/os_types.h | `6ab6a848c7bcce1e41dcbc646535536fe07155315392e5710f16fe2c96c528b3` |
| ogg/include/ogg/config_types.h | `3c6faa6b999a3f67e7a6968b4752d99c8a5806ca912d4bc0da39a28d8346661d` |
| framing.obj | `3f6c06455c2031e83b0f17bbc527e50cc9f06345dda8816ecee708aae1ca5eee` |
| bitwise.obj | `1deafaec2794b8148926098bd89fcbd95d7a55c7af821e34e3a4e9eeee092a7d` |

### Licence of the objects

These objects are a binary form of libogg and are distributed under its licence (`ogg/COPYING`), reproduced here:

```
Copyright (c) 2001, Xiphophorus

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

- Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.

- Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in the
documentation and/or other materials provided with the distribution.

- Neither the name of the Xiphophorus nor the names of its contributors
may be used to endorse or promote products derived from this software
without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```
