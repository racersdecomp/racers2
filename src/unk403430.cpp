// Unit 0x403430 - 0x403450: a unit with no code of its own between carbuilder.cpp and carbuildercollision.cpp.
// All it has is what every includer of maths.h gets: the pi constant in .rdata (0x52f2d8), the 2 pi copy in .bss
// (0x55388c) and its dynamic initialiser 0x403430 / 0x403440 (compiler-generated, not annotated).

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x52f2d8
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"

// Shared pool constant 0x52f2f0 (0.0f), not annotated (tools/shared_constants.txt); other units load it.
extern const float g_unk0x52f2f0;
const float g_unk0x52f2f0 = 0.0f;
