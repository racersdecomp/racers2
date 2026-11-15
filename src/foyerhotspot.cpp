#include "foyerhotspot.h"

// Static initialisers: 0x43c230/0x43c240 (2 pi, from maths.h), 0x43c250/0x43c260 (the factory).

// GLOBAL: LEGORACERS2 0x56cc08
cFoyerHotSpotFactory g_foyerHotSpotFactory = cFoyerHotSpotFactory("cFoyerHotSpot");

// FUNCTION: LEGORACERS2 0x43c280
cObject* cFoyerHotSpotFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cFoyerHotSpot(p_desc);
}

// FUNCTION: LEGORACERS2 0x43c2f0
void cFoyerHotSpot::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	g_unk0x55447c->FUN_0043a410(this);
}

// FUNCTION: LEGORACERS2 0x43c310
void cFoyerHotSpot::FUN_004a2fe0()
{
	if (g_unk0x55447c) {
		g_unk0x55447c->FUN_0043a420(this);
	}

	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x43c330
int cFoyerHotSpot::FUN_0043c330(const sVec3* p_pos)
{
	sVec3 d = *p_pos;
	d.m_x -= m_pos.m_x;
	d.m_y -= m_pos.m_y;
	d.m_z -= m_pos.m_z;

	if (m_radiusSq > d.m_x * d.m_x + d.m_y * d.m_y + d.m_z * d.m_z) {
		return 1;
	}

	return 0;
}
