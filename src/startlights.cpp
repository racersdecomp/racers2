#include "startlights.h"

#include "factoryrefs.h"

#include <math.h>

// Static initialisers: 0x40eb70 (2 pi, from maths.h), 0x40eb90, 0x40ebc0, 0x40ebf0, 0x40ec10,
// 0x40ec40 and 0x40ec70 (the cRaceStartPos factory).

// The frame timer (FUN_inline_GetFrameTimer, objectlist.h) is a function-local static shared with
// cObjectList's frame function (0x6ff520, guard 0x6ff500).

// GLOBAL: LEGORACERS2 0x52f7c0
const float g_k0x52f7c0 = 0.8f;
// GLOBAL: LEGORACERS2 0x55e240
const float g_unk0x55e240 = g_k0x52f7c0 * 3.0f - g_k0x52f7c0;

// GLOBAL: LEGORACERS2 0x52f7d0
const float g_k0x52f7d0 = 0.25f;
// GLOBAL: LEGORACERS2 0x52f7d4
const float g_k0x52f7d4 = 1.0f;
// GLOBAL: LEGORACERS2 0x52f7d8
const float g_k0x52f7d8 = 0.25f;
// GLOBAL: LEGORACERS2 0x55e1b8
const float g_unk0x55e1b8 = 1.0f / g_k0x52f7d0;

// GLOBAL: LEGORACERS2 0x55e408
sName24 g_noname("noname");

// GLOBAL: LEGORACERS2 0x53e9f4
const float g_k0x53e9f4 = 0.5f;
// GLOBAL: LEGORACERS2 0x55e1bc
const float g_unk0x55e1bc = 1.0f / g_k0x53e9f4;

// GLOBAL: LEGORACERS2 0x52f7dc
const float g_k0x52f7dc = 0.25f;
// GLOBAL: LEGORACERS2 0x55e264
const float g_unk0x55e264 = 1.0f / g_k0x52f7dc;

// GLOBAL: LEGORACERS2 0x55e248
cRaceStartPosFactory g_raceStartPosFactory("cRaceStartPos");

// FUNCTION: LEGORACERS2 0x40ecb0
cObject* cRaceStartPosFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cRaceStartPos(p_desc);
}

// FUNCTION: LEGORACERS2 0x40ed60
void cStartLightSet::FUN_0040ed60()
{
	int i;

	for (i = 0; i < 6; i++) {
		if (m_nodes[i] == 0) {
			if ((m_nodes[i] = g_unk0x67a318.FUN_004bd4f0()) == 0) {
				break;
			}
		}
	}

	m_count = i;
	for (; i < 6; i++) {
		m_nodes[i] = 0;
	}

	m_flag = 0;
}

// FUNCTION: LEGORACERS2 0x40ef50
void cStartLightSet::FUN_0040ef50()
{
	if (m_flag == 1 && m_nodes[0]) {
		int dist = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(&m_nodes[0]->m_unk0x10);

		if (m_count == 6 && (float) dist + 10.0f > 0.1f) {
			sCameraFrustum* frustum = &g_unk0x679ef0->m_unk0x270;
			sVec3* pos = &m_nodes[0]->m_unk0x10;
			sVec3* normal = frustum->m_normals;
			sVec3* end = frustum->m_normalsEnd;

			for (; normal < end; normal++) {
				sVec3* point = normal + 6;
				float d = (pos->m_x - point->m_x) * normal->m_x;
				d += (pos->m_y - point->m_y) * normal->m_y;
				d += (pos->m_z - point->m_z) * normal->m_z;
				if (d <= -10.0f) {
					return;
				}
			}

			cUnk0x549dfcView* renderer = (cUnk0x549dfcView*) g_unk0x549dfc;
			renderer->m_unk0x7c->VTable0x00(4, 0, (sModelMesh*) this, dist);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40f010
void cStartLightSet::FUN_0040f010(int p_unused)
{
	sUnk0x67a318Node** p = m_nodes;

	if (*p) {
		((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x124(5);
		float size = (*p)->m_unk0x38;
		float unk = (*p)->m_unk0x34;
		((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x144((*p)->m_unk0x20.m_unk0x00, (*p)->m_unk0x48, size, unk);

		for (int i = 0; i < m_count; i++, p++) {
			if (*p) {
				((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x148(*p);
			}
		}

		((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x124(6);
	}
}

// FUNCTION: LEGORACERS2 0x40f0a0
void cStartLightSet::FUN_0040f0a0()
{
	sUnk0x67a318Node** p = m_nodes;

	for (int i = 0; i < m_count; i++, p++) {
		g_unk0x67a318.FUN_004bd590(*p);
		*p = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x40f320
cStartLights::cStartLights(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x58(0), m_lights(this), m_unk0x98(-1), m_unk0xa0(0), m_unk0xa4(0),
	  m_unk0xa8(0)
{
}

// SYNTHETIC: LEGORACERS2 0x40f3a0
// cStartLights::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x40f3c0
cStartLights::~cStartLights()
{
}

// FUNCTION: LEGORACERS2 0x40f740
void cPointLight::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		FUN_004bece0();
	}

	cObject::FUN_004a2f10();
	FUN_004bee30();
	FUN_004bed30(!((m_flags & 8) | ((m_flags >> 1) & 8)));
}

// FUNCTION: LEGORACERS2 0x40f790
void cStartLights::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();

	if (m_unk0xac) {
		m_unk0xac->FUN_004a2fe0();
		if (m_unk0xac) {
			delete m_unk0xac;
		}
		m_unk0xac = 0;
	}

	((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004c0ee0(m_unk0xb0, 1);
}

// FUNCTION: LEGORACERS2 0x40fb70
void cStartLights::FUN_0040fb70()
{
	cUnk0x4af2f0* sound = FUN_004af2f0(1);

	if (m_unk0xa4) {
		sound->VTable0x3c((cSoundVoice*) m_unk0xa4);
		m_unk0xa4 = 0;
	}

	if (m_unk0xa0) {
		sound->VTable0x3c((cSoundVoice*) m_unk0xa0);
		m_unk0xa0 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x410040
void cStartLights::FUN_00410040()
{
	m_unk0x98 = -1;
	FUN_00410090(0, 0);
	FUN_00410090(1, 0);
	FUN_00410090(2, 0);
	m_lights.FUN_0040f0a0();
	m_unk0xa0->VTable0x38();
	m_unk0xa4->VTable0x38();
}

// FUNCTION: LEGORACERS2 0x410280
float cStartLights::FUN_00410280()
{
	if (m_unk0x98 == -1) {
		return -1.0f;
	}

	if (m_unk0x98 >= 4) {
		return 0.0f;
	}

	if (m_unk0x98 == 0) {
		return -1.0f;
	}

	float f = (g_k0x52f7c0 - m_unk0x9c) + (float) (m_unk0x98 - 1) * g_k0x52f7c0;
	f -= g_unk0x55e240;

	if (f < -g_k0x52f7d0) {
		return -1.0f;
	}

	if (f > g_k0x52f7d0) {
		return 0.0f;
	}

	return (g_k0x52f7d4 - g_k0x52f7d8) * (g_k0x52f7d0 - (float) fabs(f)) * g_unk0x55e1b8 + g_k0x52f7d8;
}

// FUNCTION: LEGORACERS2 0x410330
void cStartLights::FUN_00410330()
{
	m_lights.FUN_0040ef50();
}

// STUB: LEGORACERS2 0x40edb0
int cStartLightSet::FUN_0040edb0()
{
	return 0;
}

// STUB: LEGORACERS2 0x40f3d0
void cStartLights::FUN_004a2f10()
{
}

// STUB: LEGORACERS2 0x40fdd0
int cStartLights::VTable0x18(float p_time)
{
	return 0;
}

// STUB: LEGORACERS2 0x410090
void cStartLights::FUN_00410090(int p_which, int p_unused)
{
}

// FUNCTION: LEGORACERS2 0x410340
cStartLightsManager::cStartLightsManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_state(6), m_time(0), m_lights(0)
{
}

// SYNTHETIC: LEGORACERS2 0x410390
// cStartLightsManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4103b0
cStartLightsManager::~cStartLightsManager()
{
}

inline cStartLights* FUN_inline_NewStartLights(sObjectDescHeader p_desc)
{
	return new cStartLights((sObjectDesc*) &p_desc);
}

// FUNCTION: LEGORACERS2 0x4103c0
void cStartLightsManager::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		sObjectDescHeader desc(2, sName24("Start Lights Manager"), sName24(g_unk0x553888));
		m_lights = FUN_inline_NewStartLights(desc);
	}

	cObject::FUN_004a2f10();
	m_lights->FUN_004a2f10();
	unsigned int& flags = m_lights->m_flags;
	flags |= 0x400000;
}

// FUNCTION: LEGORACERS2 0x410470
void cStartLightsManager::FUN_004a2fe0()
{
	m_lights->FUN_004a2fe0();
	if (m_lights) {
		delete m_lights;
	}

	cObject::FUN_004a2fe0();
}

// STUB: LEGORACERS2 0x4104a0
int cStartLightsManager::VTable0x18(float p_time)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4107b0
void cStartLightsManager::FUN_004107b0()
{
	m_state = 6;
	m_lights->FUN_00410040();
}

// FUNCTION: LEGORACERS2 0x4107c0
void FUN_004107c0()
{
	g_unk0x5543f8.FUN_004086e0();
	int v = g_unk0x554474->m_unk0x60;
	FUN_inline_GetFrameTimer()->FUN_004a3810(v);
}

// FUNCTION: LEGORACERS2 0x410810
int FUN_00410810()
{
	char buf[16];

	if (FUN_004b4a60("/script")) {
		FUN_004b4a80("/script", buf, 0xf);
		return (int) FUN_0047f990(buf);
	}

	sUnk0x53e3c0* game = g_unk0x53e3c0;

	switch (game->m_unk0x08) {
	case 6:
		if (game->m_unk0x10 == 5) {
			if (g_unk0x554484->FUN_00411c80(game->m_unk0x0c) == 0) {
				return (int) FUN_0047f990("boss_intro");
			}
		}
		else {
			return (int) FUN_0047f990("standard_intro");
		}
		break;
	case 8:
		return (int) FUN_0047f990("demo_intro");
	}

	return 0;
}
