// Unit 0x511ff0 - 0x512010: a C++ unit with no code of its own, linked between codebook.c and mapping0.c of the
// statically linked libvorbis (cmake/lr2_libs.cmake puts it there; it lives outside src/*.cpp so the src glob does
// not pick it up). All it has is what every includer of speedconv.h + maths.h gets: pi, 2.2374146 and 3.6 in .rdata
// (0x5376f0 - 0x5376f8), the 2 pi copy in .bss (0x6ff030) and its dynamic initialiser 0x511ff0 / 0x512000
// (compiler-generated, not annotated). Same shape as unk433790.cpp. Evidence: the jmp thunk + pi initialiser pair at
// 0x511ff0 / 0x512000 between vorbis_book_decodevv_add and mapping0_copy_info, and the Rich header's C++ (11, 8966)
// object count (lay21). Whatever else the original object held was discarded by /OPT:REF (UNVERIFIED).

#include "speedconv.h"
#include "maths.h"

// LIB-PULL-PAD (op203, track LIB-LINK; temporary scaffolding): an external symbol for the engine-library pull pad (see the
// /include directive naming it). An empty function: /OPT:ICF folds it into an existing identical body, so it adds no bytes.
void Unk511ff0LinkAnchor()
{
}
