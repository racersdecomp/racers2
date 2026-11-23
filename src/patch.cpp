#include "speedconv.h"
#include "patch.h"

#include "maths.h"
#include "descinit.h"

// 0x4c2e00 / 0x4c2e10: maths.h initialiser thunk (not annotated).

// The default placement, built in place from inline-built vector temporaries (descinit.h) by the
// original's initialiser 0x4c2e20 / 0x4c2e30.
// GLOBAL: LEGORACERS2 0x67a450
sDescPlacement g_unk0x67a450 = sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
	1.0f, 1.0f, 0.0f);

// Initialised by 0x4c2ee0 / 0x4c2ef0 (compiler-generated).
// GLOBAL: LEGORACERS2 0x67a418
sObjectDescHeader g_unk0x67a418 = sObjectDescHeader(2, String24("NoName"), String24(g_unk0x553888));

// Initialised by 0x4c2f50 / 0x4c2f60 (compiler-generated).
// GLOBAL: LEGORACERS2 0x67a480
cRegisterPatch g_patchFactory;

// FUNCTION: LEGORACERS2 0x4c2f80
cObject* cRegisterPatch::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cGeneralStatic(9, p_desc);
}
