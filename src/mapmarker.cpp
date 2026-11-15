#include "mapmarker.h"
#include "gamestatics.h"

#include <stdio.h>

// Static initialisers: 0x42d0b0/0x42d0c0 (2 pi, from maths.h), 0x42d0d0/0x42d0e0, 0x42d0f0/0x42d100,
// 0x42d120/0x42d130 (gamestatics.h), 0x42d150/0x42d160, 0x42d180/0x42d190 (the two values
// below), 0x42d1b0/0x42d1c0 (the factory).

// GLOBAL: LEGORACERS2 0x5306ac
static const float g_unkEight = 0.8f;
static float g_unkBlend = g_unkEight * 3.0f - g_unkEight;
// GLOBAL: LEGORACERS2 0x5306b0
static const float g_unkQuarter2 = 0.25f;
static float g_unkInvQuarter2 = 1.0f / g_unkQuarter2;

// GLOBAL: LEGORACERS2 0x56bb08
cMapMarkerFactory g_mapMarkerFactory("cMapMarker");

// GLOBAL: LEGORACERS2 0x53fb90
cObjectFactory* g_unk0x53fb90 = &g_mapMarkerFactory;

// FUNCTION: LEGORACERS2 0x42d1e0
cObject* cMapMarkerFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cMapMarker(p_desc);
}

// FUNCTION: LEGORACERS2 0x42d5f0
void cHudManager::FUN_0042d5f0(const sVec3* p_pos, float* p_out)
{
	FUN_inline_Rotate(p_pos->m_x, p_pos->m_y, p_pos->m_z, p_out);
	p_out[0] = m_scaleX * p_out[0];
	p_out[1] = m_scaleY * p_out[1];

	if (p_out[0] < 0.0f) {
		p_out[0] = 0.0f;
	}
	else if (p_out[0] > m_width) {
		p_out[0] = m_width;
	}

	if (p_out[1] < 0.0f) {
		p_out[1] = 0.0f;
	}
	else if (p_out[1] > m_height) {
		p_out[1] = m_height;
	}

	p_out[0] = p_out[0] - m_width * 0.5f;
	p_out[1] = p_out[1] - m_height * 0.5f;
}
