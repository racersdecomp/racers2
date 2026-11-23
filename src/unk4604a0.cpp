// Unit 0x4604a0 - 0x4604c0: a unit with no code of its own between voiceplayer.cpp and scrollingmenu.cpp.
// All it has is what every includer of maths.h gets: the pi constant in .rdata (0x53267c), the 2 pi copy in .bss
// (0x570c50) and its dynamic initialiser 0x4604a0 / 0x4604b0 (compiler-generated, not annotated).

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x53267c
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
