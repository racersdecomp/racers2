#include "effectsmanager.h"
#include "random.h"

// The wind of the effects manager (m_unk0x5c): a position that drifts with a random gust velocity,
// re-rolled every m_interval seconds. The smoke and geyser particles move with it. Unit
// 0x47b210 - 0x47b4f0; no static initialisers.

extern float g_unk0x5790d0; // frame time

// GLOBAL: LEGORACERS2 0x533194
const float g_unk0x533194 = 0.003f;

// FUNCTION: LEGORACERS2 0x47b230
cUnk0x47b230::cUnk0x47b230()
{
	m_pos.m_x = 0;
	m_pos.m_y = 0;
	m_pos.m_z = 0;
	m_gust.m_x = 0;
	m_gust.m_y = 0;
	m_gust.m_z = 0;
	m_strength = 5.0f;
	m_interval = 0.5f;
	m_timer = 0;
}

// FUNCTION: LEGORACERS2 0x47b260
void cUnk0x47b230::FUN_0047b260()
{
	m_oldPos = m_pos;
	m_timer = m_timer - g_unk0x5790d0;
	if (m_timer <= 0.0f) {
		float range = (0.01f * m_strength) * g_unk0x5790d0;
		float wide = range + range;
		sVec3 r;
		r.m_x = FUN_004b99b0()->m_float1.FUN_inline_Next();
		r.m_y = FUN_004b99b0()->m_float1.FUN_inline_Next();
		r.m_z = FUN_004b99b0()->m_float1.FUN_inline_Next();
		float x = (r.m_x - 1.0f) * wide;
		float y = (r.m_y - 1.0f) * range;
		float z = (r.m_z - 1.0f) * wide;
		sVec3 g;
		g.m_x = (x + x) - wide;
		g.m_y = (y + y) - range;
		g.m_z = (z + z) - wide;
		m_gust = g;
		m_timer = (FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f) * m_interval + 0.3f;
	}
	else {
		m_pos.m_x = m_gust.m_x * 0.1f + m_pos.m_x;
		m_pos.m_y = m_gust.m_y * 0.1f + m_pos.m_y;
		m_pos.m_z = m_gust.m_z * 0.1f + m_pos.m_z;
	}
}

// FUNCTION: LEGORACERS2 0x47b400
sVec3* cUnk0x47b230::FUN_0047b400(float p_scale)
{
	float scale = p_scale * g_unk0x533194;
	float x = (FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f) * scale;
	float y = (FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f) * scale;
	float z = (FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f) * scale;
	m_offset.m_x = (x + x) - scale;
	m_offset.m_y = (y + y) - scale;
	m_offset.m_z = (z + z) - scale;
	return &m_offset;
}
