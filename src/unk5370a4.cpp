#include "maths.h"
#include "unk5370a4.h"

// Compilation unit 0x4f5d40 - 0x4f60d0. 0x4f5d40 (jmp thunk) / 0x4f5d50: compiler-generated
// dynamic initialiser of this unit's copy of g_twoPi, from maths.h. Not annotated.
// 0x4f5da0 is the scalar deleting destructor of both classes (folded), 0x4f5dc0 the atexit
// function of the static in FUN_004f5d60 (not annotated).

// FUNCTION: LEGORACERS2 0x4f5d60
cUnk0x5370a4* FUN_004f5d60()
{
	// The guard of s_unk.
	// GLOBAL: LEGORACERS2 0x6e4e80
	// ?$S4@?1??FUN_004f5d60@@YAPAVcUnk0x5370a4@@XZ@4EA

	// GLOBAL: LEGORACERS2 0x6e4e88
	// ?s_unk@?1??FUN_004f5d60@@YAPAVcUnk0x5370a4@@XZ@4VcUnk0x53709c@@A
	static cUnk0x53709c s_unk;
	return &s_unk;
}

// STUB: LEGORACERS2 0x4f5dd0
int cUnk0x53709c::VTable0x04(int p_a)
{
	return 1;
}
