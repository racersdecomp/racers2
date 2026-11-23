#include "speedconv.h"
#include "startlights.h"

// The statics of gamestatics.h (which the AI headers include) are written out below, in this unit's
// own order; keep the header from adding a second copy.
#define GAMESTATICS_H
#include "factoryrefs.h"
#include "cutscene.h"
#include "flare.h"
#include "gamemanager.h"
#include "aisupervisor.h"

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

// This unit's own constants (rdata 0x52f7b8 - 0x52f7e0). 0x52f89c (255.0), 0x52f8a4 (2.0) and 0x52f8a8 (0.6)
// are shared with other units and stay literals.
// GLOBAL: LEGORACERS2 0x52f7b8
const float g_k0x52f7b8 = 0.0f;
// GLOBAL: LEGORACERS2 0x52f7bc
const float g_k0x52f7bc = 5.0f;
// GLOBAL: LEGORACERS2 0x52f7c4
const float g_k0x52f7c4 = 4.0f;
// GLOBAL: LEGORACERS2 0x52f7c8
const float g_k0x52f7c8 = 2.0f;
// GLOBAL: LEGORACERS2 0x52f7cc
const float g_k0x52f7cc = 2.0f;
// GLOBAL: LEGORACERS2 0x52f7e0
const float g_k0x52f7e0 = 5.0f;

// GLOBAL: LEGORACERS2 0x55e408
String24 g_slNoname = String24("noname");

// GLOBAL: LEGORACERS2 0x53e9f4
const float g_k0x53e9f4 = 0.5f;
// GLOBAL: LEGORACERS2 0x55e1bc
const float g_unk0x55e1bc = 1.0f / g_k0x53e9f4;

// GLOBAL: LEGORACERS2 0x52f7dc
const float g_k0x52f7dc = 0.25f;
// GLOBAL: LEGORACERS2 0x55e264
const float g_unk0x55e264 = 1.0f / g_k0x52f7dc;

// GLOBAL: LEGORACERS2 0x55e248
cRegisterRaceStartPos g_raceStartPosFactory = cRegisterRaceStartPos("cRaceStartPos");

// FUNCTION: LEGORACERS2 0x40ecb0
cObject* cRegisterRaceStartPos::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cRaceStartPos(p_desc);
}

// FUNCTION: LEGORACERS2 0x40ed60
void cStartLights::Initialise()
{
	int i;

	for (i = 0; i < 6; i++) {
		if (m_nodes[i] == 0) {
			if ((m_nodes[i] = g_unk0x67a318.GetParticle()) == 0) {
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

// FUNCTION: LEGORACERS2 0x40edb0
int cStartLights::Update()
{
	if (m_count >= 6) {
		unsigned int red = 0xffff0000;
		unsigned int green = 0xff00ff00;

		unsigned int v = (unsigned int) FUN_inline_FloatToInt(m_unk0x28 * 255.0f);
		if (v & 0x80000000) {
			v = 0;
		}
		else if (v > 0xff) {
			v = 0xff;
		}
		((sColorBGRA*) &red)->FUN_inline_Scale(v);

		float level = m_unk0x28;
		v = (unsigned int) FUN_inline_FloatToInt(level * 255.0f);
		if (v & 0x80000000) {
			v = 0;
		}
		else if (v > 0xff) {
			v = 0xff;
		}
		((sColorBGRA*) &green)->FUN_inline_Scale(v);

		switch (m_owner->m_unk0x98) {
		case 1:
			m_nodes[0]->m_unk0x1c = red;
			m_nodes[1]->m_unk0x1c = red;
			return 1;
		case 2:
			m_nodes[2]->m_unk0x1c = red;
			m_nodes[3]->m_unk0x1c = red;
			return 1;
		case 3:
			m_nodes[4]->m_unk0x1c = red;
			m_nodes[5]->m_unk0x1c = red;
			return 1;
		case 4:
		case 5:
		case 6:
			m_nodes[0]->m_unk0x1c = green;
			m_nodes[1]->m_unk0x1c = green;
			m_nodes[2]->m_unk0x1c = green;
			m_nodes[3]->m_unk0x1c = green;
			m_nodes[4]->m_unk0x1c = green;
			m_nodes[5]->m_unk0x1c = green;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x40ef50
void cStartLights::Render()
{
	if (m_flag == 1 && m_nodes[0]) {
		int dist = ((cRenderer*) gpRenderer)->FUN_004bdf00(&m_nodes[0]->m_unk0x10);

		if (m_count == 6 && (float) dist + 10.0f > 0.1f) {
			sCameraFrustum* frustum = &gpCurrentCamera->m_unk0x270[0];
			Vector* pos = &m_nodes[0]->m_unk0x10;
			Vector* normal = frustum->m_normals;
			Vector* end = frustum->m_normalsEnd;

			for (; normal < end; normal++) {
				Vector* point = normal + 6;
				float d = (pos->m_x - point->m_x) * normal->m_x;
				d += (pos->m_y - point->m_y) * normal->m_y;
				d += (pos->m_z - point->m_z) * normal->m_z;
				if (d <= -10.0f) {
					return;
				}
			}

			cRenderer* renderer = (cRenderer*) gpRenderer;
			renderer->m_unk0x7c->VTable0x00(4, 0, (cRenderGroup*) this, dist);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40f010
void cStartLights::RenderDirectly(int p_unused)
{
	cParticle** p = m_nodes;

	if (*p) {
		((cRenderer*) gpRenderer)->VTable0x124(5);
		float size = (*p)->m_unk0x38;
		float unk = (*p)->m_unk0x34;
		((cRenderer*) gpRenderer)->VTable0x144((*p)->m_unk0x20.m_unk0x00, (*p)->m_unk0x48, size, unk);

		for (int i = 0; i < m_count; i++, p++) {
			if (*p) {
				((cRenderer*) gpRenderer)->VTable0x148(*p);
			}
		}

		((cRenderer*) gpRenderer)->VTable0x124(6);
	}
}

// FUNCTION: LEGORACERS2 0x40f0a0
void cStartLights::Shutdown()
{
	cParticle** p = m_nodes;

	for (int i = 0; i < m_count; i++, p++) {
		g_unk0x67a318.FreeParticle(*p);
		*p = 0;
	}

	m_count = 0;
}

struct sSlColor {
	unsigned char m_b, m_g, m_r, m_a;
	sSlColor(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a) : m_b(p_b), m_g(p_g), m_r(p_r), m_a(p_a) {}
};

// Both sizes of a light node (one node pointer for the two stores).
static inline void FUN_inline_SlSize(cParticle* p_node, float p_size)
{
	p_node->m_unk0x38 = p_size;
	p_node->m_unk0x3c = p_size;
}

// FUNCTION: LEGORACERS2 0x40f0e0
void cStartLights::SetupLights()
{
	Vector ofs;
	ofs.m_x = 0.0f;
	ofs.m_y = 0.3f;
	ofs.m_z = -2.6f;

	int tex = m_owner->m_unk0xb0;
	sUnk0x53e3c0* game = gpRaceData;
	if (game->m_unk0x0c == 3 && game->m_unk0x10 == 5) {
		ofs = sVec3C(0.0f, 2.4f, -1.3f);
	}

	cStartLightsCar* car = m_owner->m_unk0x58;
	Vector carPos = car->m_unk0x168;
	Matrix matrix = *car->m_unk0x54->GetMatrix();

	for (int i = 0; i < m_count; i++) {
		Vector v = ofs;
		if (i & 1) {
			v.m_y = ofs.m_y - 0.6f;
		}
		else {
			v.m_y = ofs.m_y + 0.6f;
		}

		if (i < 2) {
			v.m_x = v.m_x - 2.0f;
		}

		if (i > 3) {
			v.m_x = v.m_x + 2.0f;
		}

		v.FUN_004a4e00(matrix);
		v.m_x = carPos.m_x + v.m_x;
		v.m_y = carPos.m_y + v.m_y;
		v.m_z = carPos.m_z + v.m_z;

		if (m_nodes[i]) {
			m_nodes[i]->m_unk0x1c = *(unsigned int*) &sSlColor(0, 0, 0, 0);
			m_nodes[i]->m_unk0x10 = v;
			FUN_inline_SlSize(m_nodes[i], 1.2f);
			m_nodes[i]->m_unk0x20 = sUnk0x67a318Tex(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
			m_nodes[i]->m_unk0x48 = 4;
			*(float*) &m_nodes[i]->m_unk0x44 = -0.001f;
		}
	}

	m_flag = 1;
}

// FUNCTION: LEGORACERS2 0x40f320
cStartLightsManager::cStartLightsManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x58(0), m_lights(this), m_unk0x98(-1), m_unk0xa0(0), m_unk0xa4(0),
	  m_unk0xa8(0)
{
}

// SYNTHETIC: LEGORACERS2 0x40f3a0
// cStartLightsManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x40f3c0
cStartLightsManager::~cStartLightsManager()
{
}

struct sSlVec4 : public sVec4 {
	sSlVec4(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};

struct sSlLightDesc {
	sSlLightDesc(
		const sObjectDescHeader& p_head,
		const sVec4& p_ambient,
		const sVec4& p_diffuse,
		const sVec4& p_specular,
		const Vector& p_unk0x64,
		const sVec4& p_unk0x70
	)
		: m_head(p_head), m_ambient(p_ambient), m_diffuse(p_diffuse), m_specular(p_specular), m_unk0x64(p_unk0x64),
		  m_unk0x70(p_unk0x70)
	{
	}

	sObjectDescHeader m_head; // 0x00
	sVec4 m_ambient;          // 0x34
	sVec4 m_diffuse;          // 0x44
	sVec4 m_specular;         // 0x54
	Vector m_unk0x64;          // 0x64
	sVec4 m_unk0x70;          // 0x70
};

// FUNCTION: LEGORACERS2 0x40f3d0
void cStartLightsManager::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		m_unk0xb0 = g_renderer->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\flare01.tga", 0, -1, 1, 1);

		sObjectDescHeader head(0, String24("Start Light Source"), String24(g_unk0x553888));
		sSlLightDesc desc(
			head,
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			sVec3C(0.0f, 0.0f, 0.0f),
			sSlVec4(30.0f, 0.0f, 1.0f, 0.0f)
		);
		m_unk0xac = new cPointLight((sObjectDesc*) &desc);
		m_unk0xac->InitialiseObject();
	}

	cObject::InitialiseObject();
	m_unk0xac->FUN_004bed30(0);
	for (int i = 0; i < 3; i++) {
		m_unk0x8c[i] = 0;
	}
	m_unk0xb4 = 1.0f;
}

// FUNCTION: LEGORACERS2 0x40f740
void cPointLight::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		FUN_004bece0();
	}

	cObject::InitialiseObject();
	FUN_004bee30();
	FUN_004bed30(!((m_flags & 8) | ((m_flags >> 1) & 8)));
}

// FUNCTION: LEGORACERS2 0x40f790
void cStartLightsManager::ShutDownObject()
{
	cObject::ShutDownObject();

	if (m_unk0xac) {
		m_unk0xac->ShutDownObject();
		if (m_unk0xac) {
			delete m_unk0xac;
		}
		m_unk0xac = 0;
	}

	((cRenderer*) gpRenderer)->UnloadTexture(m_unk0xb0, 1);
}

// FUNCTION: LEGORACERS2 0x40f7e0
void cStartLightsManager::LoadStartSounds()
{
	if (m_unk0xa0 == 0 && m_unk0xa4 == 0) {
		cPS2SoundInterface* sound = FUN_004af2f0(1);
		String24 name321("321");
		String24 nameGo("Go");
		static sFileName Filename321 = sFileName("Game Data\\sounds\\common\\321.vag");
		static sFileName FilenameGo = sFileName("Game Data\\sounds\\common\\Go.vag");
		static sSoundDesc Effect321(name321, Filename321, m_name, 0);
		static sSoundDesc EffectGo(nameGo, FilenameGo, m_name, 0);
		sound->VTable0x34(&Effect321, this, 0);
		sound->VTable0x34(&EffectGo, this, 0);
		m_unk0xa0 = sound->VTable0x44(this, &name321);
		m_unk0xa4 = sound->VTable0x44(this, &nameGo);
	}
}

// FUNCTION: LEGORACERS2 0x40fb70
void cStartLightsManager::FUN_0040fb70()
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

struct sSlVec4B : public sVec4 {
	sSlVec4B(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x40fbc0
void cStartLightsManager::Begin(int p_a)
{
	if (p_a == 0) {
		m_unk0x8c[0] = g_renderer->FUN_004c06f0("LIGHT1");
		m_unk0x8c[1] = g_renderer->FUN_004c06f0("LIGHT2");
		m_unk0x8c[2] = g_renderer->FUN_004c06f0("LIGHT3");

		sUnk0x4c06d0** p = m_unk0x8c;
		for (int i = 0; i < 3; i++, p++) {
			sUnk0x4c06d0* material = *p;
			if (material) {
				*(sVec4*) &(*p)->m_diffuse = sSlVec4B(0.0f, 0.0f, 0.0f, 0.0f);
				*(sVec4*) &(*p)->m_ambient = sSlVec4B(0.0f, 0.0f, 0.0f, 0.0f);
				*(sVec4*) &(*p)->m_emissive = sSlVec4B(0.1f, 0.1f, 0.1f, 0.0f);
			}
		}
	}
	else {
			sStartLightsCars* cars = (sStartLightsCars*) g_unk0x554474->m_unk0x64;
			m_unk0x58 = cars->m_cars[cars->m_index];

			Matrix matrix = *m_unk0x58->m_unk0x54->GetMatrix();
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 0.1f;
			v.m_z = -2.0f;
			v.FUN_004a4e00(matrix);

			Vector* carPos = &m_unk0x58->m_unk0x168;
			v.m_x = v.m_x + carPos->m_x;
			v.m_y = v.m_y + carPos->m_y;
			v.m_z = v.m_z + carPos->m_z;
			m_unk0xac->m_position = v;
			m_unk0xac->FUN_004bee30();

			m_unk0x98 = 0;
			m_unk0x9c = g_k0x52f7c0;
			m_lights.Initialise();
			m_lights.SetupLights();
	}
}

// A light colour built as a temporary and copied into the light as one block.
struct sStartLightsColour : public sVec4 {
	sStartLightsColour(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};

// Sets the brightness of the light set and updates its colour (virtual slot 0x04).
inline void FUN_inline_SetLevel(cStartLightsManager* p_this, float p_level)
{
	p_this->m_lights.m_unk0x28 = p_level;
	cStartLights* lights = &p_this->m_lights;
	lights->Update();
}

// FUNCTION: LEGORACERS2 0x40fdd0
int cStartLightsManager::VTable0x18(float p_time)
{
	m_unk0xb4 = 1.0f;
	if (m_unk0xa8 == 0) {
		sStartLightsCars* cars = (sStartLightsCars*) g_unk0x554474->m_unk0x64;
		if (cars == 0) {
			return 0;
		}

		m_unk0x58 = cars->m_cars[cars->m_index];
		FUN_00410090(0, 0);
		FUN_00410090(1, 0);
		FUN_00410090(2, 0);
		m_unk0xa8 = 1;
	}

	int state = m_unk0x98;
	if (state == -1 || state == 6) {
		m_unk0xb4 = 0.0f;
		FUN_inline_SetLevel(this, 0.0f);
		return 0;
	}

	p_time = m_unk0x9c - p_time;
	m_unk0x9c = p_time;
	if (p_time <= 0.0f) {
		m_unk0x98 = state + 1;
		m_unk0x9c = g_k0x52f7c0;
		cStartLightsVoice* voice = 0;
		switch (m_unk0x98) {
		case 1:
			voice = m_unk0xa0;
			FUN_00410090(0, 1);
			break;
		case 2:
			voice = m_unk0xa0;
			FUN_00410090(1, 1);
			break;
		case 3:
			voice = m_unk0xa0;
			FUN_00410090(2, 1);
			break;
		case 4:
			voice = m_unk0xa4;
			FUN_00410090(0, 2);
			FUN_00410090(1, 2);
			FUN_00410090(2, 2);
			m_unk0x9c = g_k0x52f7c4;
			break;
		case 5:
			m_unk0x9c = g_k0x52f7c8;
			break;
		case 6:
			m_unk0xb4 = 0.0f;
			m_unk0xac->FUN_004bed30(0);
			break;
		}
		if (voice) {
			voice->VTable0x34();
		}
	}
	else if (state == 5) {
		float f = (1.0f / g_k0x52f7c8) * p_time;
		f *= g_k0x52f7e0;
		m_unk0xb4 = f;
		m_unk0xac->m_diffuse = sStartLightsColour(0.0f, f, 0.0f, 0.0f);
		m_unk0xac->FUN_004bee30();
		m_unk0xb4 = m_unk0xb4 / g_k0x52f7e0;
		FUN_00410090(0, 2);
		FUN_00410090(1, 2);
		FUN_00410090(2, 2);
	}

	FUN_inline_SetLevel(this, m_unk0xb4);
	return 1;
}

// FUNCTION: LEGORACERS2 0x410040
void cStartLightsManager::FUN_00410040()
{
	m_unk0x98 = -1;
	FUN_00410090(0, 0);
	FUN_00410090(1, 0);
	FUN_00410090(2, 0);
	m_lights.Shutdown();
	m_unk0xa0->VTable0x38();
	m_unk0xa4->VTable0x38();
}

struct sSlVec4C : public sVec4 {
	sSlVec4C(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x410090
void cStartLightsManager::FUN_00410090(int p_which, int p_mode)
{
	sVec4 col;

	if (p_mode == 0) {
		col = sSlVec4C(0.1f, 0.1f, 0.1f, 0.0f);
		m_unk0xac->FUN_004bed30(0);
	}
	else {
		if (p_mode == 2) {
			col = sSlVec4C(0.0f, 1.0f, 0.0f, 0.0f);
			m_unk0xac->m_diffuse = sSlVec4C(0.0f, g_k0x52f7e0, 0.0f, 0.0f);
		}
		else {
			col = sSlVec4C(1.0f, 0.0f, 0.0f, 0.0f);
			m_unk0xac->m_diffuse = sSlVec4C(g_k0x52f7e0, 0.0f, 0.0f, 0.0f);
		}

		m_unk0xac->FUN_004bee30();
		m_unk0xac->FUN_004bed30(1);
	}

	sUnk0x4c06d0* material = m_unk0x8c[p_which];
	if (material) {
		float scale;
		col.m_x = col.m_x * (scale = m_unk0xb4);
		col.m_y = col.m_y * scale;
		col.m_z = col.m_z * scale;
		col.m_w = col.m_w * scale;
		*(sVec4*) &material->m_emissive = col;
	}
}

// FUNCTION: LEGORACERS2 0x410280
float cStartLightsManager::FUN_00410280()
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
void cStartLightsManager::Render()
{
	m_lights.Render();
}


// FUNCTION: LEGORACERS2 0x410340
cStartOfRace::cStartOfRace(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_state(6), m_time(0), m_lights(0)
{
}

// SYNTHETIC: LEGORACERS2 0x410390
// cStartOfRace::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4103b0
cStartOfRace::~cStartOfRace()
{
}

inline cStartLightsManager* FUN_inline_NewStartLights(sObjectDescHeader p_desc)
{
	return new cStartLightsManager((sObjectDesc*) &p_desc);
}

// FUNCTION: LEGORACERS2 0x4103c0
void cStartOfRace::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		sObjectDescHeader head(2, String24("Start Lights Manager"), String24(g_unk0x553888));
		sObjectDescHeader desc = head;
		m_lights = new cStartLightsManager((sObjectDesc*) &desc);
	}

	cObject::InitialiseObject();
	m_lights->InitialiseObject();
	unsigned int& flags = m_lights->m_flags;
	flags |= 0x400000;
}

// FUNCTION: LEGORACERS2 0x410470
void cStartOfRace::ShutDownObject()
{
	m_lights->ShutDownObject();
	if (m_lights) {
		delete m_lights;
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4104a0
int cStartOfRace::VTable0x18(float p_time)
{
	int result = 1;
	int i;

	switch (m_state) {
	case 0:
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			cLegoRacer* player = (cLegoRacer*) gpRaceData->m_players[i];
			player->VTable0x7c(0);
			player->VTable0x74(1);
		}

		m_lights->Begin(0);
		m_state = 1;
		m_time = 0.0f;
		break;
	case 1:
		m_time = p_time + m_time;
		if (m_time >= g_k0x52f7b8) {
			g_unk0x5543f8.SetCamerasActive();
			m_time = 0.0f;
			if (g_unk0x554474->m_unk0x60 != 0) {
				m_state = 3;
				RestartTimersAndObjects();
			}
			else {
				m_unk0x64 = (void*) GetStartOfRaceScript();
				if (m_unk0x64 != 0) {
					((cEventList*) m_unk0x64)->Activate((cCutsceneTarget*) gpRaceData->m_players[0], 1);
					m_state = 2;
				}
				else {
					m_state = 3;
					RestartTimersAndObjects();
				}
			}

			break;
		}
		break;
	case 2:
		if (((cEventList*) m_unk0x64)->IsRunning() == 0) {
			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				cLegoRacer* player = (cLegoRacer*) gpRaceData->m_players[i];
				if (player->m_unk0xa8) {
					player->m_unk0xac = 1;
				}
			}

			m_state = 3;
			RestartTimersAndObjects();
			break;
		}
		break;
	case 3:
		m_time = p_time + m_time;
		if (m_time >= g_k0x52f7bc) {
			m_lights->Begin(1);
			m_state = 4;
			m_time = 0.0f;
			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				((cLegoRacer*) gpRaceData->m_players[i])->StartSequenceInitiated();
			}

			break;
		}
		break;
	case 4:
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			cLegoRacer* player = (cLegoRacer*) gpRaceData->m_players[i];
			float* t = (float*) ((char*) player + 0x124);
			if (*t == 0.0f) {
				if (player->GetControlData(0)->m_flags & 1) {
					*t = m_lights->FUN_00410280();
				}
			}
			else {
				if (!(player->GetControlData(0)->m_flags & 1)) {
					*t = 0.0f;
				}
			}
		}

		if (m_lights->m_unk0x98 >= 4) {
			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				((cLegoRacer*) gpRaceData->m_players[i])->FreezePlayer(0);
				cLegoRacer* player = (cLegoRacer*) gpRaceData->m_players[i];
				float t = *(float*) ((char*) player + 0x124);
				if (t > 0.0f) {
					player->VTable0x6c(t);
				}
			}

			m_time = 0.0f;
			m_state = 5;
			break;
		}
		break;
	case 5:
		m_time = p_time + m_time;
		if (m_time > g_k0x52f7cc) {
			m_state = 6;
			break;
		}
		break;
	case 6:
		result = 0;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4107b0
void cStartOfRace::FUN_004107b0()
{
	m_state = 6;
	m_lights->FUN_00410040();
}

// FUNCTION: LEGORACERS2 0x4107c0
void cStartOfRace::RestartTimersAndObjects()
{
	g_unk0x5543f8.ReinitialiseObjectsAndManagers();
	int v = g_unk0x554474->m_unk0x60;
	FUN_inline_GetFrameTimer()->ResetTimer(v);
}

// FUNCTION: LEGORACERS2 0x410810
int cStartOfRace::GetStartOfRaceScript()
{
	char buf[16];

	if (FUN_004b4a60("/script")) {
		FUN_004b4a80("/script", buf, 0xf);
		return (int) FUN_0047f990(buf);
	}

	switch (gpRaceData->m_unk0x08) {
	case 6:
		if (gpRaceData->m_unk0x10 == 5) {
			// The save game is fetched before the argument is evaluated (a pointer value, as an accessor
			// returns one): the game pointer is then live across the ecx load and cannot share it.
			cStoryManager* save = g_unk0x554484;
			if (save->HasBossBeenDefeated(gpRaceData->m_unk0x0c) == 0) {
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
