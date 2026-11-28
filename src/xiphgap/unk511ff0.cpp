// Unit 0x511ff0 - 0x512010: a C++ unit with no code of its own, linked between codebook.c and mapping0.c of the
// statically linked libvorbis (cmake/lr2_libs.cmake puts it there; it lives outside src/*.cpp so the src glob does
// not pick it up). All it has is what every includer of speedconv.h + maths.h gets: pi, 2.2374146 and 3.6 in .rdata
// (0x5376f0 - 0x5376f8), the 2 pi copy in .bss (0x6ff030) and its dynamic initialiser 0x511ff0 / 0x512000
// (compiler-generated, not annotated). Same shape as unk433790.cpp. Evidence: the jmp thunk + pi initialiser pair at
// 0x511ff0 / 0x512000 between vorbis_book_decodevv_add and mapping0_copy_info, and the Rich header's C++ (11, 8966)
// object count (lay21). Whatever else the original object held was discarded by /OPT:REF (UNVERIFIED).

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// (0x5376f0; not annotated: the file is outside the src/ snapshot that fscore reads)
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
