// Unit 0x5052c0 - 0x5052e0: a unit with no code of its own between oggutil.cpp and obb.cpp.
// All it has is what every includer of maths.h gets: the pi constant in .rdata (0x537510), the 2 pi copy in .bss
// (0x6fc5ac) and its dynamic initialiser 0x5052c0 / 0x5052d0 (compiler-generated, not annotated).

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x537510
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
