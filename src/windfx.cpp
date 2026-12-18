#include "speedconv.h"
#include "effectsmanager.h"
#include "random.h"

// The wind of the effects manager (m_unk0x5c): a position that drifts with a random gust velocity,
// re-rolled every m_interval seconds. The smoke and geyser particles move with it. Unit
// 0x47b210 - 0x47b4f0; no static initialisers.


// FUNCTION: LEGORACERS2 0x47b230
cEffectWind::cEffectWind()
{
	m_WindVel.m_x = 0;
	m_WindVel.m_y = 0;
	m_WindVel.m_z = 0;
	m_WindDelta.m_x = 0;
	m_WindDelta.m_y = 0;
	m_WindDelta.m_z = 0;
	m_Strength = 5.0f;
	m_Swirl = 0.5f;
	m_TimeBeforeChange = 0;
}

// FUNCTION: LEGORACERS2 0x47b260
void cEffectWind::Update()
{
	m_OldWindVel = m_WindVel;
	m_TimeBeforeChange = m_TimeBeforeChange - cAtomPhysics::PhysicsDeltaTime;
	if (m_TimeBeforeChange <= 0.0f) {
		float range = (0.01f * m_Strength) * cAtomPhysics::PhysicsDeltaTime;
		float gx = cRandom::GetRandomWrapper()->m_Float1.FUN_inline_SignedScale(2.0f * range);
		float gy = cRandom::GetRandomWrapper()->m_Float1.FUN_inline_SignedScale(range);
		float gz = cRandom::GetRandomWrapper()->m_Float1.FUN_inline_SignedScale(2.0f * range);
		Vector gust(gx, gy, gz);
		m_WindDelta = gust;
		m_TimeBeforeChange = FUN_inline_NonCriticalScaled(m_Swirl) + 0.3f;
	}
	else {
		m_WindVel.m_x = m_WindDelta.m_x * 0.1f + m_WindVel.m_x;
		m_WindVel.m_y = m_WindDelta.m_y * 0.1f + m_WindVel.m_y;
		m_WindVel.m_z = m_WindDelta.m_z * 0.1f + m_WindVel.m_z;
	}
}

// FUNCTION: LEGORACERS2 0x47b400
Vector* cEffectWind::GetGust(float p_scale)
{
	float scale = p_scale * 0.003f;
	Vector v;
	float rx = (cRandom::GetRandomWrapper()->m_Float1.FUN_inline_Next() - 1.0f) * scale;
	v.m_x = (rx + rx) - scale;
	float ry = (cRandom::GetRandomWrapper()->m_Float1.FUN_inline_Next() - 1.0f) * scale;
	v.m_y = (ry + ry) - scale;
	float rz = (cRandom::GetRandomWrapper()->m_Float1.FUN_inline_Next() - 1.0f) * scale;
	v.m_z = (rz + rz) - scale;
	m_Gust = v;
	return &m_Gust;
}
