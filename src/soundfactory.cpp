#include "speedconv.h"
#include "maths.h"
#include "soundfactory.h"

#include "soundmanager.h"

#include <string.h>

// Compilation unit 0x4ff8e0 - 0x4ff970. 0x4ff8e0 (jmp thunk) / 0x4ff8f0: compiler-generated
// initialiser of this unit's DOUBLE_PI (0x6f9afc), from maths.h; 0x4ff900 / 0x4ff910: constructs the
// factory object g_soundFactory. Not annotated.

// GLOBAL: LEGORACERS2 0x6f9ae0
cRegisterSound g_soundFactory = cRegisterSound("Sound");

// GLOBAL: LEGORACERS2 0x54b9cc
cObjectFactory* pRegisterSound = &g_soundFactory;

