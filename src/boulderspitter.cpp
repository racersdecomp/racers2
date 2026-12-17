#include "speedconv.h"
#include "boulderspitter.h"
#include "flare.h" // gTheGameManager.m_pEffectsManager
#include "mathmacros.h"
#include "random.h"

#include <math.h>

// Static initialisers: 0x46f720/0x46f730 (2 pi, from maths.h), 0x46fa50/0x46fa60 (the factory).

// Out-of-unit callees.
// 0x4b99b0 returns the random generator singleton (random.h).


// Defined further down, where the original has its initialiser 0x46fa60: its name string follows the
// strings of the functions before it (D14).

// GLOBAL: LEGORACERS2 0x547358
cObjectFactory* pRegisterBoulderSpitter = &g_boulderSpitterFactory;

// FUNCTION: LEGORACERS2 0x46f740
cBoulderSpitter::cBoulderSpitter(sInitBoulderSpitter* p_desc)
	: cObject(tGeneral, p_desc, 0), m_desc2(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), "NoName", g_emptyName)
{
	m_desc2 = *p_desc;
}

// FUNCTION: LEGORACERS2 0x46f7d0
void cBoulderSpitter::InitialiseObject()
{
	if (!GetControl().GetMemAlloced()) {
		m_model = cModel::Read("game data\\common\\effects\\explosions\\models\\rock2.md2", 1, 0, 0);
		cRenderer* renderer = gpRenderer;
		if (renderer->m_detailLevel < 5) {
			sBoulderSpitterParams* params = &m_desc2.m_params;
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
	sBoulderSpitterParams* params = &m_desc2.m_params;

	m_timer = cAtomPhysics::PhysicsDeltaMS + m_timer;
	if (m_interval <= m_timer) {
		if (cRandom::GetRandomWrapper()->m_criticalEnabled != 0) {
			m_timer = m_timer - m_interval;

			cRandom* r = cRandom::GetRandomWrapper();
			unsigned int v;
			if (r->m_criticalEnabled == 0) {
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
				if (r->m_criticalEnabled == 0) {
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

