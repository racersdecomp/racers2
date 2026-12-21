#include "Engine/Core/Speed Conversion.h"
#include "Engine/Core/maths.h"
#include "Engine/Sound/cSound.h"

#include "Engine/Sound/PC Sound Engine.h"

#include <string.h>

// Compilation unit 0x4ff8e0 - 0x4ff970. 0x4ff8e0 (jmp thunk) / 0x4ff8f0: compiler-generated
// initialiser of this unit's TWOPI (0x6f9afc), from maths.h; 0x4ff900 / 0x4ff910: constructs the
// factory object gRegisterSound. Not annotated.

// GLOBAL: LEGORACERS2 0x6f9ae0
cRegisterSound gRegisterSound = cRegisterSound("Sound");

// GLOBAL: LEGORACERS2 0x54b9cc
cObjectFactory* pRegisterSound = &gRegisterSound;

