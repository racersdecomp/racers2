#include "carbuilderwheel.h"

#include "carbuilderbrick.h"
#include "maths.h"

// 0x403fb0 / 0x403fc0: the maths.h 2 pi initialiser of this unit (g_twoPi copy at 0x5538c0).

// Creates the car builder's wheel object. The name is a guess.
// FUNCTION: LEGORACERS2 0x403fd0
cCarBuilderBrick* FUN_00403fd0()
{
	sObjectDescModel desc = (sObjectDescModel&) sObjectDescInit(
		sObjectDescHeadCB(sObjectFlags(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), sName24("NoName"), sName24(g_unk0x553888)),
		sPlacementDescInit(sVec3InitCB(0.0f, 0.0f, 0.0f), sQuatInit(sVec3InitCB(0.0f, 0.0f, 0.0f), 1.0f), 0.5f, 0.5f, 0.0f),
		"game data\\Arctic\\Objects\\Models\\cwheel.md2"
	);

	cCarBuilderBrick* wheel = new cCarBuilderBrick(&desc);
	wheel->FUN_004a2f10();
	return wheel;
}

// FUNCTION: LEGORACERS2 0x404100
sVec3InitCB::sVec3InitCB(float p_x, float p_y, float p_z)
{
	m_x = p_x;
	m_y = p_y;
	m_z = p_z;
}

// FUNCTION: LEGORACERS2 0x404120
sQuatInit::sQuatInit(const sVec3& p_v, float p_w)
{
	*(sVec3*) this = p_v;
	m_w = p_w;
}

// FUNCTION: LEGORACERS2 0x404150
sObjectFlags::sObjectFlags(int p_a, int p_b, int p_c, int p_d, unsigned char p_e, int p_f, unsigned char p_g, int p_h, int p_i, int p_j)
{
	m_bit0 = p_d;
	m_bit1 = p_a;
	m_bit2 = p_c;
	m_bit3 = p_b;
	m_bit4 = p_f;
	m_bits5 = p_e;
	m_bits13 = p_g;
	m_bit21 = 0;
	m_bit22 = p_h;
	m_bit23 = p_i;
	m_bit24 = 0;
	m_bit25 = p_j;
	m_bits26 = 0;
}

// FUNCTION: LEGORACERS2 0x4041e0
sObjectDescHeadCB::sObjectDescHeadCB(const sObjectFlags& p_flags, const sName24& p_name, const sName24& p_parentName)
	: m_flags(p_flags), m_name(p_name), m_parentName(p_parentName)
{
}

// FUNCTION: LEGORACERS2 0x404210
sPlacementDescInit::sPlacementDescInit(const sVec3& p_pos, const sQuat& p_rot, float p_a, float p_b, float p_c)
{
	m_pos = p_pos;
	m_rot = p_rot;
	m_unk0x1c = p_a;
	m_unk0x20 = p_b;
	m_unk0x24 = p_c;
}

// FUNCTION: LEGORACERS2 0x404260
sObjectDescInit::sObjectDescInit(const sObjectDescHeadCB& p_head, const sPlacementDesc& p_placement, sFileName p_model)
	: m_head(p_head), m_placement(p_placement), m_model(p_model)
{
}

// FUNCTION: LEGORACERS2 0x4042a0
void FUN_004042a0(cObject* p_object)
{
	p_object->FUN_004a2fe0();
	delete p_object;
}
