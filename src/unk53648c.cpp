#include "speedconv.h"
#include "unk53648c.h"

#include "maths.h"

// 0x4c1cb0 / 0x4c1cc0: maths.h initialiser thunk (not annotated).

// FUNCTION: LEGORACERS2 0x4c1cd0
cUnk0x53648c::cUnk0x53648c()
{
}

// 0x4c1ce0: scalar deleting destructor, shared by both vtables (compiler-generated).

// 0x4c1d00: in-class inline slot VTable0x08 (unk53648c.h): an inline-kind COMDAT never ICF-folds with its identical
// extern twin 0x4ac0e0 (cDisplay::InitialisePlatformSpecificGeometry), which the original keeps apart (D39).

// FUNCTION: LEGORACERS2 0x4c1d10
int cUnk0x53648c::GetNVRStatusInfo(int, int, int, int)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c1d20 FOLDED
void cUnk0x53648c::SeekNVRFile(int, int, int)
{
}

// Identical to VTable0x1c; the linker folded them into 0x4c1d20.
// FUNCTION: LEGORACERS2 0x4c1d20 FOLDED
void cUnk0x53648c::ReadNVRFile(int, int, int)
{
}

// Identical to VTable0x1c; the linker folded them into 0x4c1d20.
// FUNCTION: LEGORACERS2 0x4c1d20 FOLDED
void cUnk0x53648c::WriteNVRFile(int, int, int)
{
}

// FUNCTION: LEGORACERS2 0x4c1d30
cUnk0x5364c0* FUN_004c1d30()
{
	// UNSURE-NAME
	static cUnk0x53648c s_bergShared;
	return &s_bergShared;
}

// 0x4c1d70: atexit destructor of s_bergShared (compiler-generated).

// SYNTHETIC: LEGORACERS2 0x4c1ce0
// cUnk0x5364c0::`scalar deleting destructor'
