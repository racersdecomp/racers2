// Unit 0x403430 - 0x403450: a unit with no code of its own between carbuilder.cpp and carbuildercollision.cpp.
// All it has is what every includer of maths.h gets: the pi constant in .rdata (0x52f2d8), the 2 pi copy in .bss
// (0x55388c) and its dynamic initialiser 0x403430 / 0x403440 (compiler-generated, not annotated).

#include "speedconv.h"
#include "maths.h"

// Shared pool constant 0x52f2f0 (0.0f), not annotated (tools/shared_constants.txt); other units load it.
extern const float g_unk0x52f2f0;
const float g_unk0x52f2f0 = 0.0f;
