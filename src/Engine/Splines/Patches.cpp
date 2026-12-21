#include "Engine/Core/Speed Conversion.h"
#include "Engine/Splines/Patches.h"

#include "Engine/Core/maths.h"
#include "Engine/Core/Description Init.h"

// 0x4c2e00 / 0x4c2e10: maths.h initialiser thunk (not annotated).

// A default name nothing reads (no code reference; the PC keeps the unreferenced .data word and its
// string ahead of the unit's own strings). UNSURE-NAME
// GLOBAL: LEGORACERS2 0x54a648
char* g_patchDefaultName = "Default name";

// The default placement, built in place from inline-built vector temporaries (Description Init.h) by the
// original's initialiser 0x4c2e20 / 0x4c2e30.
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67a450
sPlacementDesc g_patchPlacement = sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
	1.0f, 1.0f, 0);

// Initialised by 0x4c2ee0 / 0x4c2ef0 (compiler-generated).
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x67a418
sInitCObject g_patchDesc = sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(""));

// Initialised by 0x4c2f50 / 0x4c2f60 (compiler-generated).
// GLOBAL: LEGORACERS2 0x67a480
cRegisterPatch RegisterPatch;

