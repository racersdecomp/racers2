#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"

#include "factoryrefs.h"
#include "cutscene.h"
#include "flare.h"
#include "gamemanager.h"
#include "aisupervisor.h"
#include "camera.h"
#include "light.h"
#include "soundmanager.h"
#include "racemanager.h"
#include "terrain.h"
#include "gameprogress.h"

#include <math.h>
#include "window.h"

// Static initialisers: 0x40eb70 (2 pi, from maths.h), 0x40eb90, 0x40ebc0, 0x40ebf0, 0x40ec10,
// 0x40ec40 and 0x40ec70 (the cRaceStartPos factory).

// The frame timer (FUN_inline_GetFrameTimer, objectlist.h) is a function-local static shared with
// cObjectList's frame function (0x6ff520, guard 0x6ff500).

// GLOBAL: LEGORACERS2 0x52f7d4
const float g_k0x52f7d4 = 1.0f;
// GLOBAL: LEGORACERS2 0x52f7d8
const float g_k0x52f7d8 = 0.25f;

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


// GLOBAL: LEGORACERS2 0x55e248
cRegisterRaceStartPos g_raceStartPosFactory = cRegisterRaceStartPos("cRaceStartPos");

// FUNCTION: LEGORACERS2 0x40ed60
void cStartLights::Initialise()
{
	int i;

	for (i = 0; i < 6; i++) {
		if (m_nodes[i] == 0) {
			if ((m_nodes[i] = gParticleManager.GetParticle()) == 0) {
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
		cBGRA red(0xffff0000);
		cBGRA green(0xff00ff00);

		unsigned int intensity = (unsigned int) FloatToInt(m_unk0x28 * 255.0f);
		if (intensity & 0x80000000) {
			intensity = 0;
		}
		else if (intensity > 0xff) {
			intensity = 0xff;
		}
		red.FUN_inline_Scale(intensity);

		float level = m_unk0x28;
		intensity = (unsigned int) FloatToInt(level * 255.0f);
		if (intensity & 0x80000000) {
			intensity = 0;
		}
		else if (intensity > 0xff) {
			intensity = 0xff;
		}
		green.FUN_inline_Scale(intensity);

		switch (m_owner->m_unk0x98) {
		case 1:
			m_nodes[0]->m_colour = red;
			m_nodes[1]->m_colour = red;
			return 1;
		case 2:
			m_nodes[2]->m_colour = red;
			m_nodes[3]->m_colour = red;
			return 1;
		case 3:
			m_nodes[4]->m_colour = red;
			m_nodes[5]->m_colour = red;
			return 1;
		case 4:
		case 5:
		case 6:
			m_nodes[0]->m_colour = green;
			m_nodes[1]->m_colour = green;
			m_nodes[2]->m_colour = green;
			m_nodes[3]->m_colour = green;
			m_nodes[4]->m_colour = green;
			m_nodes[5]->m_colour = green;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x40ef50
void cStartLights::Render()
{
	if (m_flag == 1 && m_nodes[0]) {
		int dist = gpRenderer->GetZOrder(&m_nodes[0]->GetPosition());

		if (m_count == 6 && (float) dist + 10.0f > 0.1f) {
			cCullingPlanes* frustum = &gpCurrentCamera->m_transCullingPlanes;
			const Vector* pos = &m_nodes[0]->GetPosition();
			Vector* normal = frustum->m_normals;
			Vector* end = frustum->m_normalsEnd;

			for (; normal < end; normal++) {
				Vector* point = normal + 6;
				float planeDist = (pos->m_x - point->m_x) * normal->m_x;
				planeDist += (pos->m_y - point->m_y) * normal->m_y;
				planeDist += (pos->m_z - point->m_z) * normal->m_z;
				if (planeDist <= -10.0f) {
					return;
				}
			}

			cRenderer* renderer = gpRenderer;
			renderer->m_caches[0]->Add(tEffectRenderer, 0, this, dist);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40f010
void cStartLights::RenderDirectly(void* p_unused)
{
	cParticle** node = m_nodes;

	if (*node) {
		gpRenderer->SetRenderPipeline(tParticleRendering);
		gpRenderer->SetupParticleRendering((*node)->m_texture.m_page, (*node)->m_transparency, (*node)->FUN_inline_GetXSize(), (*node)->FUN_inline_GetMaxSize());

		for (int i = 0; i < m_count; i++, node++) {
			if (*node) {
				gpRenderer->RenderParticle(**node);
			}
		}

		gpRenderer->SetRenderPipeline(tUndoParticleRendering);
	}
}

// FUNCTION: LEGORACERS2 0x40f0a0
void cStartLights::Shutdown()
{
	cParticle** node = m_nodes;

	for (int i = 0; i < m_count; i++, node++) {
		gParticleManager.FreeParticle(*node);
		*node = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x40f0e0
void cStartLights::SetupLights()
{
	Vector ofs;
	ofs.m_x = 0.0f;
	ofs.m_y = 0.3f;
	ofs.m_z = -2.6f;

	int tex = m_owner->m_unk0xb0;
	sRaceData* game = gpRaceData;
	if (game->m_worldID == tWorldMars && game->m_trackID == 5) {
		ofs = Vector(0.0f, 2.4f, -1.3f);
	}

	cStartLightsCar* car = m_owner->m_unk0x58;
	Vector carPos = car->m_unk0x168;
	Matrix matrix = *car->m_pPhysicsObject->GetMatrix();
	int i;
	cParticle** node;
	for (i = 0, node = m_nodes; i < m_count; i++, node++) {
		Vector pos = ofs;
		if (i & 1) {
			pos.m_y = ofs.m_y - 0.6f;
		}
		else {
			pos.m_y = ofs.m_y + 0.6f;
		}

		if (i < 2) {
			pos.m_x = pos.m_x - 2.0f;
		}

		if (i > 3) {
			pos.m_x = pos.m_x + 2.0f;
		}

		pos *= matrix;
		pos.m_x = carPos.m_x + pos.m_x;
		pos.m_y = carPos.m_y + pos.m_y;
		pos.m_z = carPos.m_z + pos.m_z;

		if (*node) {
			(*node)->m_colour = cBGRA(0, 0, 0, 0);
			(*node)->m_position = pos;
			(*node)->FUN_inline_SetSize(1.2f, 1.2f);
			(*node)->m_texture = cTextureRect(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
			(*node)->m_transparency = tSaturativeColour;
			(*node)->m_zBias = -0.001f;
		}
	}

	m_flag = 1;
}

// FUNCTION: LEGORACERS2 0x40f320
cStartLightsManager::cStartLightsManager(sObjectDesc* p_desc)
	: cObject(tGeneral, p_desc, 0), m_unk0x58(0), m_lights(this), m_unk0x98(-1), m_unk0xa0(0), m_unk0xa4(0),
	  m_unk0xa8(0)
{
}

// SYNTHETIC: LEGORACERS2 0x40f3a0
// cStartLightsManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x40f3c0
cStartLightsManager::~cStartLightsManager()
{
}

struct sSlVec4 : public sColour {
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
		const sInitCObject& p_head,
		const sColour& p_ambient,
		const sColour& p_diffuse,
		const sColour& p_specular,
		const Vector& p_unk0x64,
		const sColour& p_unk0x70
	)
		: m_head(p_head), m_ambient(p_ambient), m_diffuse(p_diffuse), m_specular(p_specular), m_unk0x64(p_unk0x64),
		  m_unk0x70(p_unk0x70)
	{
	}

	sInitCObject m_head; // 0x00
	sColour m_ambient;          // 0x34
	sColour m_diffuse;          // 0x44
	sColour m_specular;         // 0x54
	Vector m_unk0x64;          // 0x64
	sColour m_unk0x70;          // 0x70
};

// FUNCTION: LEGORACERS2 0x40f3d0
void cStartLightsManager::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_unk0xb0 = gpRenderer->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\flare01.tga", 0, -1, 1, 1);

		sInitCObject head(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Start Light Source"), &String24(g_emptyName));
		sSlLightDesc desc(
			head,
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			Vector(0.0f, 0.0f, 0.0f),
			sSlVec4(30.0f, 0.0f, 1.0f, 0.0f)
		);
		m_unk0xac = new cPointLight((sObjectDesc*) &desc);
		m_unk0xac->InitialiseObject();
	}

	cObject::InitialiseObject();
	m_unk0xac->SwitchLight(0);
	for (int i = 0; i < 3; i++) {
		m_unk0x8c[i] = 0;
	}
	m_unk0xb4 = 1.0f;
}

// FUNCTION: LEGORACERS2 0x40f740
void cPointLight::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		CreateLight();
	}

	cObject::InitialiseObject();
	SetLightInfo();
	SwitchLight(!(GetControl().GetRenderSleep() | GetControl().EditorSleepAll));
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

	gpRenderer->UnloadTexture(m_unk0xb0, 1);
}

// FUNCTION: LEGORACERS2 0x40f7e0
void cStartLightsManager::LoadStartSounds()
{
	if (m_unk0xa0 == 0 && m_unk0xa4 == 0) {
		cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		String24 name321("321");
		String24 nameGo("Go");
		static sFileName Filename321 = sFileName("Game Data\\sounds\\common\\321.vag");
		static sFileName FilenameGo = sFileName("Game Data\\sounds\\common\\Go.vag");
		static sInitSoundEffect Effect321(name321, Filename321, m_name, 0);
		static sInitSoundEffect EffectGo(nameGo, FilenameGo, m_name, 0);
		sound->SfxAddSound(&Effect321, this, 0);
		sound->SfxAddSound(&EffectGo, this, 0);
		m_unk0xa0 = sound->SfxGetSound(this, &name321);
		m_unk0xa4 = sound->SfxGetSound(this, &nameGo);
	}
}

// FUNCTION: LEGORACERS2 0x40fb70
void cStartLightsManager::RemoveStartSounds()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);

	if (m_unk0xa4) {
		sound->SfxRemoveSound((cSoundVoice*) m_unk0xa4);
		m_unk0xa4 = 0;
	}

	if (m_unk0xa0) {
		sound->SfxRemoveSound((cSoundVoice*) m_unk0xa0);
		m_unk0xa0 = 0;
	}
}

struct sSlVec4B : public sColour {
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
		m_unk0x8c[0] = gpRenderer->GetMaterial((unsigned char*) "LIGHT1");
		m_unk0x8c[1] = gpRenderer->GetMaterial((unsigned char*) "LIGHT2");
		m_unk0x8c[2] = gpRenderer->GetMaterial((unsigned char*) "LIGHT3");

		cMaterial** slot = m_unk0x8c;
		for (int i = 0; i < 3; i++, slot++) {
			cMaterial* material = *slot;
			if (material) {
				*(sColour*) &(*slot)->m_diffuse = sSlVec4B(0.0f, 0.0f, 0.0f, 0.0f);
				*(sColour*) &(*slot)->m_ambient = sSlVec4B(0.0f, 0.0f, 0.0f, 0.0f);
				*(sColour*) &(*slot)->m_emissive = sSlVec4B(0.1f, 0.1f, 0.1f, 0.0f);
			}
		}
	}
	else {
			sStartLightsCars* cars = (sStartLightsCars*) gTheGameManager.m_pRaceManager->m_unk0x64;
			m_unk0x58 = cars->m_cars[cars->m_index];

			Matrix matrix = *m_unk0x58->m_pPhysicsObject->GetMatrix();
			Vector offset;
			offset.m_x = 0.0f;
			offset.m_y = 0.1f;
			offset.m_z = -2.0f;
			offset *= matrix;

			Vector* carPos = &m_unk0x58->m_unk0x168;
			offset.m_x = offset.m_x + carPos->m_x;
			offset.m_y = offset.m_y + carPos->m_y;
			offset.m_z = offset.m_z + carPos->m_z;
			m_unk0xac->m_position = offset;
			m_unk0xac->SetLightInfo();

			m_unk0x98 = 0;
			m_unk0x9c = RS_PowerWindowTime;
			m_lights.Initialise();
			m_lights.SetupLights();
	}
}

// A light colour built as a temporary and copied into the light as one block.
struct sStartLightsColour : public sColour {
	sStartLightsColour(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};

// Sets the brightness of the light set and updates its colour (virtual slot 0x04).
inline void SetLightLevel(cStartLightsManager* p_this, float p_level)
{
	p_this->m_lights.m_unk0x28 = p_level;
	cStartLights* lights = &p_this->m_lights;
	lights->Update();
}

// FUNCTION: LEGORACERS2 0x40fdd0
int cStartLightsManager::UpdateObject(float p_time)
{
	m_unk0xb4 = 1.0f;
	if (m_unk0xa8 == 0) {
		sStartLightsCars* cars = (sStartLightsCars*) gTheGameManager.m_pRaceManager->m_unk0x64;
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
		SetLightLevel(this, 0.0f);
		return 0;
	}

	p_time = m_unk0x9c - p_time;
	m_unk0x9c = p_time;
	if (p_time <= 0.0f) {
		m_unk0x98 = state + 1;
		m_unk0x9c = RS_PowerWindowTime;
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
			m_unk0xac->SwitchLight(0);
			break;
		}
		if (voice) {
			voice->StartSound();
		}
	}
	else if (state == 5) {
		float glow = (1.0f / g_k0x52f7c8) * p_time;
		glow *= g_k0x52f7e0;
		m_unk0xb4 = glow;
		m_unk0xac->m_diffuse = sStartLightsColour(0.0f, glow, 0.0f, 0.0f);
		m_unk0xac->SetLightInfo();
		m_unk0xb4 = m_unk0xb4 / g_k0x52f7e0;
		FUN_00410090(0, 2);
		FUN_00410090(1, 2);
		FUN_00410090(2, 2);
	}

	SetLightLevel(this, m_unk0xb4);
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
	m_unk0xa0->StopSound();
	m_unk0xa4->StopSound();
}


// FUNCTION: LEGORACERS2 0x410090
void cStartLightsManager::FUN_00410090(int p_which, int p_mode)
{
	sColour col;

	if (p_mode == 0) {
		col = sColour(0.1f, 0.1f, 0.1f, 0.0f);
		m_unk0xac->SwitchLight(0);
	}
	else {
		if (p_mode == 2) {
			col = sColour(0.0f, 1.0f, 0.0f, 0.0f);
			m_unk0xac->m_diffuse = sColour(0.0f, g_k0x52f7e0, 0.0f, 0.0f);
		}
		else {
			col = sColour(1.0f, 0.0f, 0.0f, 0.0f);
			m_unk0xac->m_diffuse = sColour(g_k0x52f7e0, 0.0f, 0.0f, 0.0f);
		}

		m_unk0xac->SetLightInfo();
		m_unk0xac->SwitchLight(1);
	}

	cMaterial* material = m_unk0x8c[p_which];
	if (material) {
		float scale;
		col.m_x = col.m_x * (scale = m_unk0xb4);
		col.m_y = col.m_y * scale;
		col.m_z = col.m_z * scale;
		col.m_w = col.m_w * scale;
		*(sColour*) &material->m_emissive = col;
	}
}

// FUNCTION: LEGORACERS2 0x410280
float cStartLightsManager::CalcCurrPossStartLinePower()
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

	float timeOffset = (RS_PowerWindowTime - m_unk0x9c) + (float) (m_unk0x98 - 1) * RS_PowerWindowTime;
	timeOffset -= RS_PowerBias;

	if (timeOffset < -RS_PowerStepTime) {
		return -1.0f;
	}

	if (timeOffset > RS_PowerStepTime) {
		return 0.0f;
	}

	return (g_k0x52f7d4 - g_k0x52f7d8) * (RS_PowerStepTime - (float) fabs(timeOffset)) * RS_PowerRate + g_k0x52f7d8;
}

// FUNCTION: LEGORACERS2 0x410330
void cStartLightsManager::Render()
{
	m_lights.Render();
}


// FUNCTION: LEGORACERS2 0x410340
cStartOfRace::cStartOfRace(sObjectDesc* p_desc)
	: cObject(tGeneral, p_desc, 0), m_state(tStartOfRaceStateDone), m_time(0), m_lights(0)
{
}

// SYNTHETIC: LEGORACERS2 0x410390
// cStartOfRace::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4103b0
cStartOfRace::~cStartOfRace()
{
}

// FUNCTION: LEGORACERS2 0x4103c0
void cStartOfRace::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		sInitCObject head(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Start Lights Manager"), &String24(g_emptyName));
		sInitCObject desc = head;
		m_lights = new cStartLightsManager((sObjectDesc*) &desc);
	}

	cObject::InitialiseObject();
	m_lights->InitialiseObject();
	cObjectControl& flags = m_lights->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.SetNoAutoDelete(1);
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
int cStartOfRace::UpdateObject(float p_time)
{
	int result = 1;
	int i;

	switch (m_state) {
	case tStartOfRaceStateBegin:
		for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
			cLegoRacer* player = (cLegoRacer*) gpRaceData->m_pRacer[i];
			player->SetIgnorePlayerInputs(0);
			player->StopPlayerMoving(1);
		}

		m_lights->Begin(0);
		m_state = tStartOfRaceStateFlyover;
		m_time = 0.0f;
		break;
	case tStartOfRaceStateFlyover:
		m_time = p_time + m_time;
		if (m_time >= g_k0x52f7b8) {
			gTheGameManager.SetCamerasActive();
			m_time = 0.0f;
			if (gTheGameManager.m_pRaceManager->m_unk0x60 != 0) {
				m_state = tStartOfRaceStateDelay;
				RestartTimersAndObjects();
			}
			else {
				m_unk0x64 = (void*) GetStartOfRaceScript();
				if (m_unk0x64 != 0) {
					((cEventList*) m_unk0x64)->Activate((cLegoRacer*) gpRaceData->m_pRacer[0], 1);
					m_state = tStartOfRaceStateScript;
				}
				else {
					m_state = tStartOfRaceStateDelay;
					RestartTimersAndObjects();
				}
			}

			break;
		}
		break;
	case tStartOfRaceStateScript:
		if (((cEventList*) m_unk0x64)->IsRunning() == 0) {
			for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
				cLegoRacer* player = (cLegoRacer*) gpRaceData->m_pRacer[i];
				if (player->m_unk0xa8) {
					player->m_unk0xac = 1;
				}
			}

			m_state = tStartOfRaceStateDelay;
			RestartTimersAndObjects();
			break;
		}
		break;
	case tStartOfRaceStateDelay:
		m_time = p_time + m_time;
		if (m_time >= g_k0x52f7bc) {
			m_lights->Begin(1);
			m_state = tStartOfRaceStateCountdown;
			m_time = 0.0f;
			for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
				((cLegoRacer*) gpRaceData->m_pRacer[i])->StartSequenceInitiated();
			}

			break;
		}
		break;
	case tStartOfRaceStateCountdown:
		for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
			cLegoRacer* player = (cLegoRacer*) gpRaceData->m_pRacer[i];
			float* boostTime = (float*) ((char*) player + 0x124);
			if (*boostTime == 0.0f) {
				if (player->GetControlData(0)->m_flags & 1) {
					*boostTime = m_lights->CalcCurrPossStartLinePower();
				}
			}
			else {
				if (!(player->GetControlData(0)->m_flags & 1)) {
					*boostTime = 0.0f;
				}
			}
		}

		if (m_lights->m_unk0x98 >= 4) {
			for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
				((cLegoRacer*) gpRaceData->m_pRacer[i])->FreezePlayer(0);
				cLegoRacer* player = (cLegoRacer*) gpRaceData->m_pRacer[i];
				float boostTime = *(float*) ((char*) player + 0x124);
				if (boostTime > 0.0f) {
					player->TurboBoost(boostTime);
				}
			}

			m_time = 0.0f;
			m_state = tStartOfRaceStateGo;
			break;
		}
		break;
	case tStartOfRaceStateGo:
		m_time = p_time + m_time;
		if (m_time > g_k0x52f7cc) {
			m_state = tStartOfRaceStateDone;
			break;
		}
		break;
	case tStartOfRaceStateDone:
		result = 0;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4107b0
void cStartOfRace::End()
{
	m_state = tStartOfRaceStateDone;
	m_lights->FUN_00410040();
}

// FUNCTION: LEGORACERS2 0x4107c0
void cStartOfRace::RestartTimersAndObjects()
{
	gTheGameManager.ReinitialiseObjectsAndManagers();
	int v = gTheGameManager.m_pRaceManager->m_unk0x60;
	FUN_inline_GetFrameTimer()->ResetTimer(v);
}

// FUNCTION: LEGORACERS2 0x410810
int cStartOfRace::GetStartOfRaceScript()
{
	char buf[16];

	if (FUN_004b4a60("/script")) {
		GetForceFeedbackDevice("/script", buf, 0xf);
		return (int) cEventList::GetEventList(buf);
	}

	switch (gpRaceData->m_raceType) {
	case tRaceTypeAdventureRace:
		if (gpRaceData->m_trackID == 5) {
			// The save game is fetched before the argument is evaluated (a pointer value, as an accessor
			// returns one): the game pointer is then live across the ecx load and cannot share it.
			cStoryManager* save = gTheGameManager.m_pStoryManager;
			if (save->HasBossBeenDefeated(gpRaceData->m_worldID) == 0) {
				return (int) cEventList::GetEventList("boss_intro");
			}
		}
		else {
			return (int) cEventList::GetEventList("standard_intro");
		}
		break;
	case tRaceTypeDemo:
		return (int) cEventList::GetEventList("demo_intro");
	}

	return 0;
}
