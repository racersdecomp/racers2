#include "patch.h"

#include "maths.h"

// 0x4c2e00 / 0x4c2e10: maths.h initialiser thunk (not annotated).

// Builds the default placement at run time; the original's initialiser (0x4c2e20 / 0x4c2e30)
// copies the values through stack temporaries. Its exact source shape is not known.
static sPlacementDesc FUN_inline_DefaultPlacement()
{
	sPlacementDesc desc;
	sVec3 zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	desc.m_pos = zero;
	sQuat rot;
	rot.m_x = 0.0f;
	rot.m_y = 0.0f;
	rot.m_z = 0.0f;
	rot.m_w = 1.0f;
	desc.m_rot = rot;
	desc.m_unk0x1c = 1.0f;
	desc.m_unk0x20 = 1.0f;
	desc.m_unk0x24 = 0.0f;
	return desc;
}

// GLOBAL: LEGORACERS2 0x67a450
sPlacementDesc g_unk0x67a450 = FUN_inline_DefaultPlacement();

// Initialised by 0x4c2ee0 / 0x4c2ef0 (compiler-generated).
// GLOBAL: LEGORACERS2 0x67a418
sObjectDescHeader g_unk0x67a418 = sObjectDescHeader(2, sName24("NoName"), sName24(g_unk0x553888));

// Initialised by 0x4c2f50 / 0x4c2f60 (compiler-generated).
// GLOBAL: LEGORACERS2 0x67a480
cPatchFactory g_patchFactory;

// FUNCTION: LEGORACERS2 0x4c2f80
cObject* cPatchFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cGeneralStatic(9, p_desc);
}
