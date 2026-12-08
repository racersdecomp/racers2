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

// A random value in [-p_scale, p_scale) from the given float stream. The stream is the first argument, so the
// scale is evaluated before the draw's GetRandomWrapper() call.
static inline float FUN_inline_WindDraw(cRandomFloat* p_stream, float p_scale)
{
	float r = (p_stream->FUN_inline_Next() - 1.0f) * p_scale;
	return 2.0f * r - p_scale;
}

// A cosmetic value in [0, p_max): the wrapper is the second argument, so it is fetched before p_max is read.
static inline float FUN_inline_WindScaled(float p_max, cRandom* p_random)
{
	return p_random->GetNonCriticalRandFloat() * p_max;
}

// FUNCTION: LEGORACERS2 0x47b260
void cEffectWind::Update()
{
	m_OldWindVel = m_pos;
	m_timer = m_timer - g_unk0x5790d0;
	if (m_timer <= 0.0f) {
		float range = (0.01f * m_strength) * g_unk0x5790d0;
		Vector gust;
		float gx = FUN_inline_WindDraw(&GetRandomWrapper()->m_float1, 2.0f * range);
		float gy = FUN_inline_WindDraw(&GetRandomWrapper()->m_float1, range);
		float gz = FUN_inline_WindDraw(&GetRandomWrapper()->m_float1, 2.0f * range);
		gust = Vector(gx, gy, gz);
		m_gust = gust;
		m_timer = FUN_inline_WindScaled(m_interval, GetRandomWrapper()) + 0.3f;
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
	m_offset = v;
	return &m_offset;
}
