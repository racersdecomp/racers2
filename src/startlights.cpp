#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"

#include "factoryrefs.h"
#include "checkpoint.h"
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

// The frame timer (FUN_inline_GetLoopTimeController, objectlist.h) is a function-local static shared with
// cObjectList's frame function.

// GLOBAL: LEGORACERS2 0x52f7d4
const float g_k0x52f7d4 = 1.0f;
// GLOBAL: LEGORACERS2 0x52f7d8
const float g_k0x52f7d8 = 0.25f;

// This unit's own constants. The values shared with other units (255.0, 2.0, 0.6) stay literals.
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
cRegisterRaceStartPos RegisterRaceStartPos = cRegisterRaceStartPos("cRaceStartPos");

// FUNCTION: LEGORACERS2 0x40ed60
void cStartLights::Initialise()
{
	int i;

	for (i = 0; i < 6; i++) {
		if (m_Nodes[i] == 0) {
			if ((m_Nodes[i] = gParticleManager.GetParticle()) == 0) {
				break;
			}
		}
	}

	m_Count = i;
	for (; i < 6; i++) {
		m_Nodes[i] = 0;
	}

	m_Flag = 0;
}

// FUNCTION: LEGORACERS2 0x40edb0
int cStartLights::Update()
{
	if (m_Count >= 6) {
		cBGRA red(0xffff0000);
		cBGRA green(0xff00ff00);

		unsigned int intensity = (unsigned int) FloatToInt(m_Brightness * 255.0f);
		if (intensity & 0x80000000) {
			intensity = 0;
		}
		else if (intensity > 0xff) {
			intensity = 0xff;
		}
		red.FUN_inline_Scale(intensity);

		float level = m_Brightness;
		intensity = (unsigned int) FloatToInt(level * 255.0f);
		if (intensity & 0x80000000) {
			intensity = 0;
		}
		else if (intensity > 0xff) {
			intensity = 0xff;
		}
		green.FUN_inline_Scale(intensity);

		switch (m_pOwner->m_State) {
		case tStartLightsStateLight1:
			m_Nodes[0]->Colour = red;
			m_Nodes[1]->Colour = red;
			return 1;
		case tStartLightsStateLight2:
			m_Nodes[2]->Colour = red;
			m_Nodes[3]->Colour = red;
			return 1;
		case tStartLightsStateLight3:
			m_Nodes[4]->Colour = red;
			m_Nodes[5]->Colour = red;
			return 1;
		case tStartLightsStateGo:
		case tStartLightsStateGoFade:
		case tStartLightsStateFinished:
			m_Nodes[0]->Colour = green;
			m_Nodes[1]->Colour = green;
			m_Nodes[2]->Colour = green;
			m_Nodes[3]->Colour = green;
			m_Nodes[4]->Colour = green;
			m_Nodes[5]->Colour = green;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x40ef50
void cStartLights::Render()
{
	if (m_Flag == 1 && m_Nodes[0]) {
		int dist = gpRenderer->GetZOrder(&m_Nodes[0]->GetPosition());

		if (m_Count == 6 && (float) dist + 10.0f > 0.1f) {
			cCullingPlanes* frustum = &gpCurrentCamera->TransCullingPlanes;
			const Vector* pos = &m_Nodes[0]->GetPosition();
			Vector* normal = frustum->Normals;
			Vector* end = frustum->pEndNormal;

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
			renderer->Caches[0]->Add(tEffectRenderer, 0, this, dist);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40f010
void cStartLights::RenderDirectly(void* p_unused)
{
	cParticle** node = m_Nodes;

	if (*node) {
		gpRenderer->SetRenderPipeline(tParticleRendering);
		gpRenderer->SetupParticleRendering((*node)->Texture.Page, (*node)->Transparency, (*node)->FUN_inline_GetXSize(), (*node)->FUN_inline_GetMaxSize());

		for (int i = 0; i < m_Count; i++, node++) {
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
	cParticle** node = m_Nodes;

	for (int i = 0; i < m_Count; i++, node++) {
		gParticleManager.FreeParticle(*node);
		*node = 0;
	}

	m_Count = 0;
}

// FUNCTION: LEGORACERS2 0x40f0e0
void cStartLights::SetupLights()
{
	Vector ofs;
	ofs.m_x = 0.0f;
	ofs.m_y = 0.3f;
	ofs.m_z = -2.6f;

	int tex = m_pOwner->m_FlareTexture;
	sRaceData* game = gpRaceData;
	if (game->WorldID == tWorldMars && game->TrackID == 5) {
		ofs = Vector(0.0f, 2.4f, -1.3f);
	}

	cCheckPoint* checkPoint = m_pOwner->m_pStartCheckPoint;
	Vector gateCentre = checkPoint->GetGateCentre();
	Matrix matrix = *checkPoint->cObject::pPhysicsObject->GetMatrix();
	int i;
	cParticle** node;
	for (i = 0, node = m_Nodes; i < m_Count; i++, node++) {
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
		pos.m_x = gateCentre.m_x + pos.m_x;
		pos.m_y = gateCentre.m_y + pos.m_y;
		pos.m_z = gateCentre.m_z + pos.m_z;

		if (*node) {
			(*node)->Colour = cBGRA(0, 0, 0, 0);
			(*node)->Position = pos;
			(*node)->FUN_inline_SetSize(1.2f, 1.2f);
			(*node)->Texture = cTextureRect(tex, cTextureUV(0.0f, 1.0f), cTextureUV(1.0f, 0.0f));
			(*node)->Transparency = tSaturativeColour;
			(*node)->ZBias = -0.001f;
		}
	}

	m_Flag = 1;
}

// FUNCTION: LEGORACERS2 0x40f320
cStartLightsManager::cStartLightsManager(sInitCObject* p_desc)
	: cObject(tGeneral, p_desc, 0), m_pStartCheckPoint(0), m_Lights(this), m_State(tStartLightsStateIdle), m_pCountSound(0), m_pGoSound(0),
	  m_IsSetUp(0)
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
		Red = p_x;
		Green = p_y;
		Blue = p_z;
		Alpha = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x40f3d0
void cStartLightsManager::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_FlareTexture = gpRenderer->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\flare01.tga", tMapTypeBase, -1, 1, 1);

		sInitCObject head(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Start Light Source"), &String24(g_emptyName));
		sInitPointLight desc(
			head,
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			sSlVec4(0.0f, 0.0f, 0.0f, 0.0f),
			Vector(0.0f, 0.0f, 0.0f),
			sSlVec4(30.0f, 0.0f, 1.0f, 0.0f)
		);
		m_pLightSource = new cPointLight(&desc);
		m_pLightSource->InitialiseObject();
	}

	cObject::InitialiseObject();
	m_pLightSource->SwitchLight(0);
	for (int i = 0; i < 3; i++) {
		m_LightMaterials[i] = 0;
	}
	m_Brightness = 1.0f;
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

	if (m_pLightSource) {
		m_pLightSource->ShutDownObject();
		if (m_pLightSource) {
			delete m_pLightSource;
		}
		m_pLightSource = 0;
	}

	gpRenderer->UnloadTexture(m_FlareTexture, 1);
}

// FUNCTION: LEGORACERS2 0x40f7e0
void cStartLightsManager::LoadStartSounds()
{
	if (m_pCountSound == 0 && m_pGoSound == 0) {
		cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		String24 name321("321");
		String24 nameGo("Go");
		static sFileName Filename321 = sFileName("Game Data\\sounds\\common\\321.vag");
		static sFileName FilenameGo = sFileName("Game Data\\sounds\\common\\Go.vag");
		static sInitSoundEffect Effect321(name321, Filename321, Name, 0);
		static sInitSoundEffect EffectGo(nameGo, FilenameGo, Name, 0);
		sound->SfxAddSound(&Effect321, this, 0);
		sound->SfxAddSound(&EffectGo, this, 0);
		m_pCountSound = sound->SfxGetSound(this, &name321);
		m_pGoSound = sound->SfxGetSound(this, &nameGo);
	}
}

// FUNCTION: LEGORACERS2 0x40fb70
void cStartLightsManager::RemoveStartSounds()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);

	if (m_pGoSound) {
		sound->SfxRemoveSound(m_pGoSound);
		m_pGoSound = 0;
	}

	if (m_pCountSound) {
		sound->SfxRemoveSound(m_pCountSound);
		m_pCountSound = 0;
	}
}

// FUNCTION: LEGORACERS2 0x40fbc0
void cStartLightsManager::Begin(int p_a)
{
	if (p_a == 0) {
		m_LightMaterials[0] = gpRenderer->GetMaterial((unsigned char*) "LIGHT1");
		m_LightMaterials[1] = gpRenderer->GetMaterial((unsigned char*) "LIGHT2");
		m_LightMaterials[2] = gpRenderer->GetMaterial((unsigned char*) "LIGHT3");

		cMaterial** slot = m_LightMaterials;
		for (int i = 0; i < 3; i++, slot++) {
			cMaterial* material = *slot;
			if (material) {
				(*slot)->m_Diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
				(*slot)->m_Ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
				(*slot)->m_Emissive = sMaterialColourValue(0.1f, 0.1f, 0.1f, 0.0f);
			}
		}
	}
	else {
			cCheckPointSupervisor* supervisor = gTheGameManager.pRaceManager->m_pCheckPointSupervisor;
			m_pStartCheckPoint = supervisor->m_CheckPoints[supervisor->m_Start - 1];

			Matrix matrix = *m_pStartCheckPoint->cObject::pPhysicsObject->GetMatrix();
			Vector offset;
			offset.m_x = 0.0f;
			offset.m_y = 0.1f;
			offset.m_z = -2.0f;
			offset *= matrix;

			Vector* gateCentre = &m_pStartCheckPoint->GetGateCentre();
			offset.m_x = offset.m_x + gateCentre->m_x;
			offset.m_y = offset.m_y + gateCentre->m_y;
			offset.m_z = offset.m_z + gateCentre->m_z;
			m_pLightSource->m_Position = offset;
			m_pLightSource->SetLightInfo();

			m_State = tStartLightsStateReady;
			m_StageTimeLeft = RS_PowerWindowTime;
			m_Lights.Initialise();
			m_Lights.SetupLights();
	}
}

// A light colour built as a temporary and copied into the light as one block.
struct sStartLightsColour : public sColour {
	sStartLightsColour(float p_x, float p_y, float p_z, float p_w)
	{
		Red = p_x;
		Green = p_y;
		Blue = p_z;
		Alpha = p_w;
	}
};

// Sets the brightness of the light set and updates its colour.
inline void SetLightLevel(cStartLightsManager* p_this, float p_level)
{
	p_this->m_Lights.m_Brightness = p_level;
	cStartLights* lights = &p_this->m_Lights;
	lights->Update();
}

// FUNCTION: LEGORACERS2 0x40fdd0
int cStartLightsManager::UpdateObject(float p_time)
{
	m_Brightness = 1.0f;
	if (m_IsSetUp == 0) {
		cCheckPointSupervisor* supervisor = gTheGameManager.pRaceManager->m_pCheckPointSupervisor;
		if (supervisor == 0) {
			return 0;
		}

		m_pStartCheckPoint = supervisor->m_CheckPoints[supervisor->m_Start - 1];
		SetLightColour(0, tStartLightsColourOff);
		SetLightColour(1, tStartLightsColourOff);
		SetLightColour(2, tStartLightsColourOff);
		m_IsSetUp = 1;
	}

	int state = m_State;
	if (state == tStartLightsStateIdle || state == tStartLightsStateFinished) {
		m_Brightness = 0.0f;
		SetLightLevel(this, 0.0f);
		return 0;
	}

	p_time = m_StageTimeLeft - p_time;
	m_StageTimeLeft = p_time;
	if (p_time <= 0.0f) {
		m_State = state + 1;
		m_StageTimeLeft = RS_PowerWindowTime;
		cStartLightsVoice* voice = 0;
		switch (m_State) {
		case tStartLightsStateLight1:
			voice = m_pCountSound;
			SetLightColour(0, tStartLightsColourRed);
			break;
		case tStartLightsStateLight2:
			voice = m_pCountSound;
			SetLightColour(1, tStartLightsColourRed);
			break;
		case tStartLightsStateLight3:
			voice = m_pCountSound;
			SetLightColour(2, tStartLightsColourRed);
			break;
		case tStartLightsStateGo:
			voice = m_pGoSound;
			SetLightColour(0, tStartLightsColourGreen);
			SetLightColour(1, tStartLightsColourGreen);
			SetLightColour(2, tStartLightsColourGreen);
			m_StageTimeLeft = g_k0x52f7c4;
			break;
		case tStartLightsStateGoFade:
			m_StageTimeLeft = g_k0x52f7c8;
			break;
		case tStartLightsStateFinished:
			m_Brightness = 0.0f;
			m_pLightSource->SwitchLight(0);
			break;
		}
		if (voice) {
			voice->StartSound();
		}
	}
	else if (state == tStartLightsStateGoFade) {
		float glow = (1.0f / g_k0x52f7c8) * p_time;
		glow *= g_k0x52f7e0;
		m_Brightness = glow;
		m_pLightSource->DiffuseColour = sStartLightsColour(0.0f, glow, 0.0f, 0.0f);
		m_pLightSource->SetLightInfo();
		m_Brightness = m_Brightness / g_k0x52f7e0;
		SetLightColour(0, tStartLightsColourGreen);
		SetLightColour(1, tStartLightsColourGreen);
		SetLightColour(2, tStartLightsColourGreen);
	}

	SetLightLevel(this, m_Brightness);
	return 1;
}

// FUNCTION: LEGORACERS2 0x410040
void cStartLightsManager::End()
{
	m_State = tStartLightsStateIdle;
	SetLightColour(0, tStartLightsColourOff);
	SetLightColour(1, tStartLightsColourOff);
	SetLightColour(2, tStartLightsColourOff);
	m_Lights.Shutdown();
	m_pCountSound->StopSound();
	m_pGoSound->StopSound();
}


// FUNCTION: LEGORACERS2 0x410090
void cStartLightsManager::SetLightColour(int p_which, eStartLightsColour p_colour)
{
	sMaterialColourValue col;

	if (p_colour == tStartLightsColourOff) {
		col = sMaterialColourValue(0.1f, 0.1f, 0.1f, 0.0f);
		m_pLightSource->SwitchLight(0);
	}
	else {
		if (p_colour == tStartLightsColourGreen) {
			col = sMaterialColourValue(0.0f, 1.0f, 0.0f, 0.0f);
			m_pLightSource->DiffuseColour = sColour(0.0f, g_k0x52f7e0, 0.0f, 0.0f);
		}
		else {
			col = sMaterialColourValue(1.0f, 0.0f, 0.0f, 0.0f);
			m_pLightSource->DiffuseColour = sColour(g_k0x52f7e0, 0.0f, 0.0f, 0.0f);
		}

		m_pLightSource->SetLightInfo();
		m_pLightSource->SwitchLight(1);
	}

	cMaterial* material = m_LightMaterials[p_which];
	if (material) {
		float scale;
		col.m_R = col.m_R * (scale = m_Brightness);
		col.m_G = col.m_G * scale;
		col.m_B = col.m_B * scale;
		col.m_A = col.m_A * scale;
		material->m_Emissive = col;
	}
}

// FUNCTION: LEGORACERS2 0x410280
float cStartLightsManager::CalcCurrPossStartLinePower()
{
	if (m_State == tStartLightsStateIdle) {
		return -1.0f;
	}

	if (m_State >= tStartLightsStateGo) {
		return 0.0f;
	}

	if (m_State == tStartLightsStateReady) {
		return -1.0f;
	}

	float timeOffset = (RS_PowerWindowTime - m_StageTimeLeft) + (float) (m_State - 1) * RS_PowerWindowTime;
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
	m_Lights.Render();
}


// FUNCTION: LEGORACERS2 0x410340
cStartOfRace::cStartOfRace(sInitStartOfRace* p_desc)
	: cObject(tGeneral, p_desc, 0), m_State(tStartOfRaceStateDone), m_Time(0), m_pLights(0)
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
		m_pLights = new cStartLightsManager(&desc);
	}

	cObject::InitialiseObject();
	m_pLights->InitialiseObject();
	cObjectControl& flags = m_pLights->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.SetNoAutoDelete(1);
}

// FUNCTION: LEGORACERS2 0x410470
void cStartOfRace::ShutDownObject()
{
	m_pLights->ShutDownObject();
	if (m_pLights) {
		delete m_pLights;
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4104a0
int cStartOfRace::UpdateObject(float p_time)
{
	int result = 1;
	int i;

	switch (m_State) {
	case tStartOfRaceStateBegin:
		for (i = 0; i < gpRaceData->NumberOfRacers; i++) {
			cLegoRacer* player = (cLegoRacer*) gpRaceData->m_pRacer[i];
			player->SetIgnorePlayerInputs(0);
			player->StopPlayerMoving(1);
		}

		m_pLights->Begin(0);
		m_State = tStartOfRaceStateFlyover;
		m_Time = 0.0f;
		break;
	case tStartOfRaceStateFlyover:
		m_Time = p_time + m_Time;
		if (m_Time >= g_k0x52f7b8) {
			gTheGameManager.SetCamerasActive();
			m_Time = 0.0f;
			if (gTheGameManager.pRaceManager->m_IsReplay != 0) {
				m_State = tStartOfRaceStateDelay;
				RestartTimersAndObjects();
			}
			else {
				m_pScript = GetStartOfRaceScript();
				if (m_pScript != 0) {
					m_pScript->Activate((cLegoRacer*) gpRaceData->m_pRacer[0], 1);
					m_State = tStartOfRaceStateScript;
				}
				else {
					m_State = tStartOfRaceStateDelay;
					RestartTimersAndObjects();
				}
			}

			break;
		}
		break;
	case tStartOfRaceStateScript:
		if (m_pScript->IsRunning() == 0) {
			for (i = 0; i < gpRaceData->NumberOfRacers; i++) {
				cLegoRacer* player = (cLegoRacer*) gpRaceData->m_pRacer[i];
				if (player->m_pCamera) {
					player->m_SnapCamera = 1;
				}
			}

			m_State = tStartOfRaceStateDelay;
			RestartTimersAndObjects();
			break;
		}
		break;
	case tStartOfRaceStateDelay:
		m_Time = p_time + m_Time;
		if (m_Time >= g_k0x52f7bc) {
			m_pLights->Begin(1);
			m_State = tStartOfRaceStateCountdown;
			m_Time = 0.0f;
			for (i = 0; i < gpRaceData->NumberOfRacers; i++) {
				((cLegoRacer*) gpRaceData->m_pRacer[i])->StartSequenceInitiated();
			}

			break;
		}
		break;
	case tStartOfRaceStateCountdown:
		for (i = 0; i < gpRaceData->NumberOfRacers; i++) {
			cLegoRacer* player = (cLegoRacer*) gpRaceData->m_pRacer[i];
			float* boostTime = &player->m_StartBoost;
			if (*boostTime == 0.0f) {
				if (player->GetControlData(0)->m_Buttons[1] & 1) {
					*boostTime = m_pLights->CalcCurrPossStartLinePower();
				}
			}
			else {
				if (!(player->GetControlData(0)->m_Buttons[1] & 1)) {
					*boostTime = 0.0f;
				}
			}
		}

		if (m_pLights->m_State >= tStartLightsStateGo) {
			for (i = 0; i < gpRaceData->NumberOfRacers; i++) {
				((cLegoRacer*) gpRaceData->m_pRacer[i])->FreezePlayer(0);
				cLegoRacer* player = (cLegoRacer*) gpRaceData->m_pRacer[i];
				float boostTime = player->m_StartBoost;
				if (boostTime > 0.0f) {
					player->TurboBoost(boostTime);
				}
			}

			m_Time = 0.0f;
			m_State = tStartOfRaceStateGo;
			break;
		}
		break;
	case tStartOfRaceStateGo:
		m_Time = p_time + m_Time;
		if (m_Time > g_k0x52f7cc) {
			m_State = tStartOfRaceStateDone;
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
	m_State = tStartOfRaceStateDone;
	m_pLights->End();
}

// FUNCTION: LEGORACERS2 0x4107c0
void cStartOfRace::RestartTimersAndObjects()
{
	gTheGameManager.ReinitialiseObjectsAndManagers();
	int v = gTheGameManager.pRaceManager->m_IsReplay;
	FUN_inline_GetLoopTimeController()->ResetTimer(v);
}

// FUNCTION: LEGORACERS2 0x410810
cEventList* cStartOfRace::GetStartOfRaceScript()
{
	char buf[16];

	if (HasCommandLineSwitch("/script")) {
		GetForceFeedbackDevice("/script", buf, 0xf);
		return cEventList::GetEventList(buf);
	}

	switch (gpRaceData->RaceType) {
	case tRaceTypeAdventureRace:
		if (gpRaceData->TrackID == 5) {
			// The save game is held in a local so it is fetched before the argument.
			cStoryManager* save = gTheGameManager.pStoryManager;
			if (save->HasBossBeenDefeated(gpRaceData->WorldID) == 0) {
				return cEventList::GetEventList("boss_intro");
			}
		}
		else {
			return cEventList::GetEventList("standard_intro");
		}
		break;
	case tRaceTypeDemo:
		return cEventList::GetEventList("demo_intro");
	}

	return 0;
}
