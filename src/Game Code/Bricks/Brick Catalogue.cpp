// Unit 0x403430 - 0x403450: a unit with no code of its own between Brick Builder.cpp and Brick Collision.cpp.
// All it has is what every includer of maths.h gets: the pi constant in .rdata (0x52f2d8), the 2 pi copy in .bss
// (0x55388c) and its dynamic initialiser 0x403430 / 0x403440 (compiler-generated, not annotated).

#include "Engine/Core/Speed Conversion.h"
#include "Engine/Core/maths.h"

// Shared pool constant 0x52f2f0 (0.0f), not annotated; other units load it.
