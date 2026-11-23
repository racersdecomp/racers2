// Unit 0x433790 - 0x4337b0: a unit with no code of its own between glyphtable.cpp and unk4337b0.cpp.
// All it has is what every includer of maths.h gets: the pi constant in .rdata (0x5309a0), the 2 pi copy in .bss
// (0x56be54) and its dynamic initialiser 0x433790 / 0x4337a0 (compiler-generated, not annotated).

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5309a0
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
