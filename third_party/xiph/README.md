# Vendored Xiph code

The Ogg Vorbis decoder in LEGORacers2.exe is stock Xiph code (see `notes/vorbis_library.md` in the
research notes: byte-compared against the exe).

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

`vorbis/lib/mapping0.c` ends with a stand-in caller of `bitbuffer.c` that upstream does not have (op315; see the comment there).

Only the files needed by the decoder and the encoder-side code the exe links are vendored
(no vorbisfile, vorbisenc, barkmel, psytune, tone, modes, books). Built as C with `/O2 /MT`
from `CMakeLists.txt` (block marked "Xiph"); `library_annotations.h` maps each function to its
address for reccmp.

`envelope.c` and `lsp.c` include `iir.c` / `lookup.c` after their first caller instead of at the top (op298). The game
most likely compiled the unmodified files with `/YX` (automatic precompiled headers, as in upstream's `win32/vorbis_static.dsp`),
and VC6 then emits those functions after their first caller. We do not use `/YX`: writing the .pch sometimes crashes
the compiler (C1001) in our parallel builds.
