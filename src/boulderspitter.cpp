// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x532bc0
static const float c_boulderPi = 3.1415927f;
#define LR2_UNIT_PI c_boulderPi

#include "speedconv.h"
#include "boulderspitter.h"
#include "flare.h" // g_unk0x55449c

#include <math.h>

// Parameters in the description (overlaying sPlacementDesc::m_rot onwards).
struct sBoulderSpitterParams {
	float m_unk0x00;  // 0x98 (unused)
	Vector m_center;   // 0x9c
	float m_radius;   // 0xa8
	int m_unk0x14;    // 0xac
	int m_unk0x18;    // 0xb0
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
	: cObject(9, p_desc, 0), m_desc2(0, "NoName", g_unk0x553888)
{
	m_desc2 = *(sObjectDescMember*) p_desc;
}

// FUNCTION: LEGORACERS2 0x46f7d0
void cBoulderSpitter::InitialiseObject()
{
	if ((m_flags & 0x800000) == 0) {
		m_model = cModel::FUN_004a7d40("game data\\common\\effects\\explosions\\models\\rock2.md2", 1, 0, 0);
		cUnk0x549dfcSpitterView* renderer = (cUnk0x549dfcSpitterView*) gpRenderer;
		if (renderer->m_unk0x4d0 < 5) {
			sBoulderSpitterParams* params = (sBoulderSpitterParams*) &m_desc2.m_placement.m_rot;
			params->m_rate = (5.0f / (float) renderer->m_unk0x4d0) * params->m_rate;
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

	m_timer = g_unk0x579114 + m_timer;
	if (m_interval <= m_timer) {
		if (GetRandomWrapper()->m_unk0x48 != 0) {
			m_timer = m_timer - m_interval;

			cRandom* r = GetRandomWrapper();
			unsigned int v;
			if (r->m_unk0x48 == 0) {
				v = 0;
			}
			else {
				v = FUN_inline_RandomInt(&r->m_int0);
			}

			if ((v & 3) == 0) {
				m_interval = 500.0f;
			}
			else {
				r = GetRandomWrapper();
				float f = params->m_rate;
				if (r->m_unk0x48 == 0) {
					f = 0.0f;
				}
				else {
					f = FUN_inline_RandomFloat(&r->m_float0) * f;
				}
				m_interval = (params->m_rate * 0.5f + f) * 1000.0f;
			}

			r = GetRandomWrapper();
			float angle = c_boulderPi + c_boulderPi;
			if (r->m_unk0x48 == 0) {
				angle = 0.0f;
			}
			else {
				angle = FUN_inline_RandomFloat(&r->m_float0) * angle;
			}

			// match-only: a fresh generator pointer and a named draw (X15 numbering: the seed is loaded before the
			// multiplier only with this symbol count); the float-typed ?: loads the shared 0.0f as a float.
			cRandom* r2 = GetRandomWrapper();
			float radiusParam = params->m_radius;
			float rf;
			double radius = r2->m_unk0x48 == 0 ? 0.0f : (rf = FUN_inline_RandomFloat2(&r2->m_float0), rf * radiusParam);

			Vector pos = params->m_center;
			pos.m_x = sin(angle) * radius + pos.m_x;
			pos.m_z = cos(angle) * radius + pos.m_z;
			g_unk0x55449c->m_unk0x64->InitiateVolanicBoulder(&pos, params->m_unk0x14, params->m_unk0x18, m_model);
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

