#include "speedconv.h"
#include "effectsmanager.h"
#include "random.h"

// The wind of the effects manager (m_unk0x5c): a position that drifts with a random gust velocity,
// re-rolled every m_interval seconds. The smoke and geyser particles move with it. Unit
// 0x47b210 - 0x47b4f0; no static initialisers.

extern float g_unk0x5790d0; // frame time

// FUNCTION: LEGORACERS2 0x47b230
cEffectWind::cEffectWind()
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

// A random value in [-p_scale, p_scale] from a draw in [1, 2).
static inline float FUN_inline_WindSym(float p_r, float p_scale)
{
	p_r = (p_r - 1.0f) * p_scale;
	return (p_r + p_r) - p_scale;
}

// FUNCTION: LEGORACERS2 0x47b260
void cEffectWind::Update()
{
	m_OldWindVel = m_pos;
	m_timer = m_timer - g_unk0x5790d0;
	if (m_timer <= 0.0f) {
		float range = (0.01f * m_strength) * g_unk0x5790d0;
		float wide = range + range;
		Vector r;
		r.m_x = GetRandomWrapper()->m_float1.FUN_inline_Next();
		r.m_y = GetRandomWrapper()->m_float1.FUN_inline_Next();
		r.m_z = GetRandomWrapper()->m_float1.FUN_inline_Next();
		Vector g;
		g.m_x = FUN_inline_WindSym(r.m_x, range + range);
		g.m_y = FUN_inline_WindSym(r.m_y, range);
		g.m_z = FUN_inline_WindSym(r.m_z, wide);
		m_gust = g;
		m_timer = (GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * m_interval + 0.3f;
	}
	else {
		m_pos.m_x = m_gust.m_x * 0.1f + m_pos.m_x;
		m_pos.m_y = m_gust.m_y * 0.1f + m_pos.m_y;
		m_pos.m_z = m_gust.m_z * 0.1f + m_pos.m_z;
	}
}

// FUNCTION: LEGORACERS2 0x47b400
Vector* cEffectWind::GetGust(float p_scale)
{
	float scale = p_scale * 0.003f;
	Vector v;
	float rx = (GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * scale;
	v.m_x = (rx + rx) - scale;
	float ry = (GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * scale;
	v.m_y = (ry + ry) - scale;
	float rz = (GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * scale;
	v.m_z = (rz + rz) - scale;
	Vector* out = &m_offset;
	*out = v;
	return out;
}
