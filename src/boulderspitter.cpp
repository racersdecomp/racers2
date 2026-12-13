#include "speedconv.h"
#include "boulderspitter.h"
#include "flare.h" // gTheGameManager.m_pEffectsManager
#include "mathmacros.h"
#include "random.h"

#include <math.h>

// Parameters in the description (overlaying sPlacementDesc::m_rot onwards).
struct sBoulderSpitterParams {
	float m_unk0x00;  // 0x98 (unused)
	Vector m_center;   // 0x9c
	float m_radius;   // 0xa8
	float m_unk0x14;    // 0xac
	float m_unk0x18;    // 0xb0
	float m_rate;     // 0xb4 (sObjectDesc::m_unk0x5c)
};

// Static initialisers: 0x46f720/0x46f730 (2 pi, from maths.h), 0x46fa50/0x46fa60 (the factory).

// Out-of-unit callees.
// 0x4b99b0 returns the random generator singleton (random.h).


// Defined further down, where the original has its initialiser 0x46fa60: its name string follows the
// strings of the functions before it (D14).
extern cRegisterBoulderSpitter g_boulderSpitterFactory;

// GLOBAL: LEGORACERS2 0x547358
cObjectFactory* g_unk0x547358 = &g_boulderSpitterFactory;

// FUNCTION: LEGORACERS2 0x46f740
cBoulderSpitter::cBoulderSpitter(sObjectDesc* p_desc)
	: cObject(tGeneral, p_desc, 0), m_desc2(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), "NoName", g_unk0x553888)
{
	m_desc2 = *(sObjectDescMember*) p_desc;
}

// FUNCTION: LEGORACERS2 0x46f7d0
void cBoulderSpitter::InitialiseObject()
{
	if ((m_flags.FUN_inline_Bits() & 0x800000) == 0) {
		m_model = cModel::FUN_004a7d40("game data\\common\\effects\\explosions\\models\\rock2.md2", 1, 0, 0);
		cRenderer* renderer = gpRenderer;
		if (renderer->m_detailLevel < 5) {
			sBoulderSpitterParams* params = (sBoulderSpitterParams*) &m_desc2.m_placement.m_rot;
			params->m_rate = (5.0f / (float) renderer->m_detailLevel) * params->m_rate;
		}
	}

	cObject::InitialiseObject();
	m_timer = 0;
	m_interval = 0;
}

// FUNCTION: LEGORACERS2 0x46f840
int cBoulderSpitter::UpdateObject(float p_time)
{
	sBoulderSpitterParams* params = (sBoulderSpitterParams*) &m_desc2.m_placement.m_rot;

	m_timer = cAtomPhysics::PhysicsDeltaMS + m_timer;
	if (m_interval <= m_timer) {
		if (cRandom::GetRandomWrapper()->m_unk0x48 != 0) {
			m_timer = m_timer - m_interval;

			cRandom* r = cRandom::GetRandomWrapper();
			unsigned int v;
			if (r->m_unk0x48 == 0) {
				v = 0;
			}
			else {
				v = r->m_int0.FUN_inline_Next();
			}

			if ((v & 3) == 0) {
				m_interval = 500.0f;
			}
			else {
				r = cRandom::GetRandomWrapper();
				float f = params->m_rate;
				if (r->m_unk0x48 == 0) {
					f = 0.0f;
				}
				else {
					f = r->m_float0.FUN_inline_Next01() * f;
				}
				m_interval = (params->m_rate * 0.5f + f) * 1000.0f;
			}

			float angle = FUN_inline_ScaledRandFloat(g_pi + g_pi);

			float radius = FUN_inline_ScaledRandFloat(params->m_radius);

			Vector pos = params->m_center;
			pos.m_x = sinf(angle) * radius + pos.m_x;
			pos.m_z = cosf(angle) * radius + pos.m_z;
			gTheGameManager.m_pEffectsManager->m_pExplosionManager->InitiateVolanicBoulder(pos, params->m_unk0x14, params->m_unk0x18, m_model);
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x46fa20
void cBoulderSpitter::ShutDownObject()
{
	cObject::ShutDownObject();
	ModelTracker.DeleteModel(m_model);
	m_model = 0;
}

// GLOBAL: LEGORACERS2 0x571c40
cRegisterBoulderSpitter g_boulderSpitterFactory = cRegisterBoulderSpitter("cBoulderSpitter");

