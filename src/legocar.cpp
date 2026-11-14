#include "legocar.h"

// Static initialisers: 0x440610/0x440620 (2 pi, from maths.h), 0x440630 (g_noname), 0x440650,
// 0x440680, 0x4406b0, 0x4406e0 (float constants), 0x440710 (wheel model names), 0x440800 (factory).

const float g_unk0x53157c = 0.25f;
const float g_unk0x531588 = 0.8f;
const float g_unk0x53158c = 0.25f;

// GLOBAL: LEGORACERS2 0x56d980
sName24 g_noname("noname");

// GLOBAL: LEGORACERS2 0x56d998
sFileName g_wheelModels[14] = {
	sFileName("Game Data\Arctic\Cars\Models\buggy_wheel.MD2"),
	sFileName("Game Data\objects\bricks\adventures\wheel jeep.MD2"),
	sFileName("Game Data\objects\bricks\car_craze\wheels\chill_wheel.MD2"),
	sFileName("Game Data\objects\bricks\car_craze\wheels\freeze_wheel.MD2"),
	sFileName("Game Data\objects\bricks\car_craze\wheels\lightor_wheel.MD2"),
	sFileName("Game Data\objects\bricks\car_craze\wheels\warrior_wheel.MD2"),
	sFileName("Game Data\objects\bricks\car_craze\wheels\duster_wheel.MD2"),
	sFileName("Game Data\objects\bricks\car_craze\wheels\ghost_wheel.MD2"),
	sFileName("Game Data\objects\bricks\car_craze\wheels\snake_wheel.MD2"),
	sFileName("Game Data\Arctic\Cars\Models\buggy_wheel.MD2"),
	sFileName("Game Data\Arctic\Cars\Models\buggy_wheel.MD2"),
	sFileName("Game Data\Arctic\Cars\Models\buggy_wheel.MD2"),
	sFileName("Game Data\Arctic\Cars\Models\buggy_wheel.MD2"),
	sFileName("Game Data\Arctic\Cars\Models\buggy_wheel.MD2")};

// GLOBAL: LEGORACERS2 0x56d6b8
cLegoCarFactory g_legoCarFactory("cLegoCar");

// FUNCTION: LEGORACERS2 0x440830
cObject* cLegoCarFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	sLegoCarDesc* desc = (sLegoCarDesc*) p_desc;
	*(sVec3*) &((sGeneralMobileDesc*) desc)->m_unk0x60 = FUN_inline_Vec3(0.44036695f, 0.35294116f, 1.0666666f);
	desc->m_unk0xf8 = 0.5f;
	return new cLegoCar(desc);
}

// FUNCTION: LEGORACERS2 0x4408a0
cLegoCar::cLegoCar(sLegoCarDesc* p_desc)
	: cCar(p_desc), m_unk0x1bc(p_desc->m_unk0x104), m_unk0x1d4(0), m_unk0x1f4(0), m_unk0x204(0),
	  m_unk0x214(0), m_unk0x218(0), m_unk0x21c(0), m_unk0x25c(0), m_unk0x260(0), m_unk0x264(0),
	  m_unk0x268(0), m_unk0x290(0), m_unk0x294(p_desc->m_unk0x108), m_unk0x29c(0), m_unk0x2c4(0),
	  m_unk0x2c8(0), m_unk0x2cc(0)
{
	for (int i = 0; i < 4; i++) {
		m_wheels[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x440950
int cLegoCar::VTable0x50()
{
	return sizeof(cLegoCar);
}

// FUNCTION: LEGORACERS2 0x440980
cUnk0x5308d0::~cUnk0x5308d0()
{
}
