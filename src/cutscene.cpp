#include "speedconv.h"
#include "hud.h"
#include "gamestatics.h"
#include "startlights.h"
#include "cutscene.h"
#include "unk554470.h"
#include "unk5544a8.h"
#include "event.h"
#include "foyer.h"
#include "animmaster.h"
#include "foyerhotspot.h"
#include "unk5331f0.h"

#include "unk447190.h"
#include "eventlist.h"
#include "splinelinker.h"
#include "carbuilderwheel.h"
#include "generalmobile.h"
#include "minifig.h"
#include "vec2.h"

#include <string.h>

// Views of other units forward inline to the real classes.
#include "inputstate.h"
#include "gameflow.h"
#include "memmanager.h"
#include "soundmanager.h"
#include "gamemanager.h"
#include "secondaryfxmanager.h"



// Compiler-generated: the maths.h 2 pi initialiser (0x47ee30/0x47ee40, 0x572f24), a "noname"
// String24 global (0x47ee50/0x47ee60), four float globals computed at start-up (0x47ee70 -
// 0x47ef10) and the static description below (0x47ef30/0x47ef40).

// Description the object is constructed with. (A macro only so that reccmp's GLOBAL parser sees
// the variable name last on the line.)
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x572de0
sInitCObject g_cutSceneInit = sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName));

// GLOBAL: LEGORACERS2 0x5332d8
extern const float g_unk0x5332d8 = 0.5f;

// GLOBAL: LEGORACERS2 0x5332dc
extern const float g_unk0x5332dc = 0.25f;

// GLOBAL: LEGORACERS2 0x5332e0
extern const float g_ffRampTime = 1.25f; // fast forward speed-up time. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x5332e4
extern const float g_ffMaxSpeed = 3.0f; // fast forward top speed. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x533338
extern const float g_unk0x533338 = -1.0f / 30.0f;

// At most 64 entries: this unit's start-up globals follow at 0x572f1c (startlights.h RS_PowerBias), 0x572f20 and
// 0x572f24 (2 pi).
// GLOBAL: LEGORACERS2 0x572e1c
cEventList* cEventList::m_pEventTable[64];

// PS2 cEventList statics of Scripted Event List.cpp.
// GLOBAL: LEGORACERS2 0x572f28
char cEventList::m_Keyword[0x40]; // PS2 cEventList::m_Keyword; 0x572f68 is this unit's g_noName

// The explicitly zero-initialised statics: they follow the hashed .bss walk in declaration order (rule D10).
// GLOBAL: LEGORACERS2 0x572f80
int cEventList::m_numLoaded = 0;

// GLOBAL: LEGORACERS2 0x572f84
char* cEventList::m_pBuffer = 0;

// GLOBAL: LEGORACERS2 0x572f88
char* cEventList::m_pCurrent = 0;

// GLOBAL: LEGORACERS2 0x572f8c
char* cEventList::m_pEnd = 0;

// GLOBAL: LEGORACERS2 0x572f90
float cEventList::m_TimeStamp = 0.0f;

// GLOBAL: LEGORACERS2 0x572f94
int cEventList::m_bAnyScriptActive = 0;

// FUNCTION: LEGORACERS2 0x47efa0
cEventList::cEventList(sFileName& p_name)
	: cObject(tGeneralM2, &g_cutSceneInit, 0), m_state(tEventListStateInactive), m_validTriggerObject(0), m_actorCount(0), m_soundCount(0),
	  m_numEvents(0), m_endTime(0), m_canCancel(1), m_fadeIn(1), m_hasCarPosition(0), m_hasFigPosition(0), m_savePositions(0),
	  m_unk0xa2c(), m_name(p_name), m_scriptName("noname"), m_storyScript(0), m_jumpPointWorld(0)
{
}

// SYNTHETIC: LEGORACERS2 0x47f080
// cEventList::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x47f0a0
cEventList::~cEventList()
{
}

// Initialise: create the 12 camera rigs and the two overlays, build the event list and prepare
// the events (events of type 2 after the others).
// FUNCTION: LEGORACERS2 0x47f0b0
void cEventList::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_actors = new cScriptActor[12];

		// The guard of s_desc.
		// static local at 0x572ddc (not a reccmp GLOBAL: D8)
		// ?$S23@?4??InitialiseObject@cEventList@@UAEXXZ@4EA

		// static local at 0x572d58 (not a reccmp GLOBAL: D8)
		// ?s_desc@?4??InitialiseObject@cEventList@@UAEXXZ@4UsInitSplineLinker@@A
		static sInitSplineLinker s_desc(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
										String24(g_emptyName), String24(g_emptyName));

		int i;
		for (i = 0; i < 2; i++) {
			m_overlays[i] = new cSplineLinker(&s_desc);
			m_overlays[i]->InitialiseObject();
			m_overlays[i]->GetControl().SetUpdateSleep(1);
		}

		if (gpRaceData->m_adventureMode != 0 || gTheGameManager.m_gameState == tGSBonus) {
			Build();
		}

		for (i = 0; i < m_numEvents; i++) {
			if (m_events[i]->m_type != tEventTextBox) {
				m_events[i]->Initialise();
			}
		}

		for (i = 0; i < m_numEvents; i++) {
			if (m_events[i]->m_type == tEventTextBox) {
				m_events[i]->Initialise();
			}
		}

		cScriptActor* actor = m_actors;
		int count = 12;
		do {
			actor->Initialise();
			actor++;
		} while (--count);
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x47f330
void cEventList::ShutDownObject()
{
	int i;

	cObject::ShutDownObject();

	for (i = 11; i >= 0; i--) {
		m_actors[i].Shutdown();
	}

	for (i = m_numEvents - 1; i >= 0; i--) {
		m_events[i]->Shutdown();
	}

	for (i = m_numEvents - 1; i >= 0; i--) {
		delete m_events[i];
	}

	cSoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	for (i = m_soundCount - 1; i >= 0; i--) {
		sound->SfxRemoveSound(m_sounds[i].m_sound);
	}

	for (i = 1; i >= 0; i--) {
		m_overlays[i]->ShutDownObject();
		delete m_overlays[i];
	}

	delete[] m_actors;
}

// FUNCTION: LEGORACERS2 0x47f420
int cEventList::UpdateObject(float p_time)
{
	switch (m_state) {
	case tEventListStateStart:
		Start();
		m_state = tEventListStateActive;
		gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(tScreenFadeIn, 0);
		return 1;
	case tEventListStateActive:
		return ProcessStateActive(p_time);
	case tEventListStateYesNo:
		return ProcessStateYesNo(p_time);
	case tEventListStateSparkyMenu:
		return ProcessStateSparkyMenu(p_time);
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x47f4b0
int cEventList::ProcessStateActive(float p_time)
{
	if (m_time < 0.0f) {
		float time = p_time + m_time;
		m_time = time;
		if (time >= 0.0f) {
			if (m_savePositions != 0) {
				Vector* pos = m_racer->GetPosition();
				m_savedPosition = *pos;
				Quaternion* rot = m_racer->GetOrientation();
				m_savedOrientation = *rot;
			}

			m_racer->SetPosition(m_carPosition->m_pos, 0);
			m_racer->SetOrientation(m_carPosition->m_rot, 0);
			m_racer->FreezePlayer(1);
			if (m_hasFigPosition != 0) {
				if (m_racerMode != tRacerModeOnFoot) {
					((cLegoNormalRacer*) m_racer)->SetModeStanding();
				}

				cGeneralMobile* node = m_racer->GetCurrentMobile();
				node->SetPos(m_figPosition->m_pos);
				node->SetRot(m_figPosition->m_rot);
				node->GetControl().SetPhysicsSleep(1);
			}

			gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(tScreenFadeBlack, 0);
			m_state = tEventListStateStart;
			return 1;
		}
	}
	else {
		ProcessFastForward(p_time);
		m_time = p_time + m_time;
		UpdateActors(p_time);
		ExecutePendingEvents();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x47f630
int cEventList::ProcessStateYesNo(float p_time)
{
	UpdateActors(p_time);
	cSecondaryManager* state = FUN_inline_SecondaryManager();
	if (state->IsYesNoSubMenuActive() == 0) {
		if (state->GetLastYesNoSubMenuResult() != 0) {
			m_state = tEventListStateActive;
			m_result = tEventListResultYes;
		}
		else {
			m_result = tEventListResultNo;
			DeActivate();
		}

		gTheGameManager.m_pNPCTextManager->SetTimerSpeed(1.0f);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x47f6a0
int cEventList::ProcessStateSparkyMenu(float p_time)
{
	UpdateActors(p_time);
	cSecondaryManager* manager = FUN_inline_SecondaryManager();
	if (manager->m_secState != tSSMenu && manager->m_secState != tSSLoad && manager->m_secState != tSSSave) {
		m_state = tEventListStateActive;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x47f6e0
void cEventList::FlushPositionEvents()
{
	while (m_nextEvent < m_numEvents) {
		cScriptedEvent* event = m_events[m_nextEvent];
		if (event->m_type == tEventActorPosition) {
			event->Execute();
		}

		m_nextEvent++;
	}
}

// FUNCTION: LEGORACERS2 0x47f730
void cEventList::ExecutePendingEvents()
{
	if (m_time <= m_endTime) {
		while (m_nextEvent < m_numEvents) {
			cScriptedEvent* event = m_events[m_nextEvent];
			if (event->m_time > m_time) {
				break;
			}

			event->Execute();
			m_nextEvent++;
		}

		if (m_canCancel) {
			unsigned int buttons = FUN_inline_SecondaryManager()->m_pControls->ReadButtons() & 0x202;
			if (!buttons && !m_skipArmed) {
				m_skipArmed = 1;
			}
			else if (buttons && m_skipArmed) {
				if (!m_result) {
					m_result = tEventListResultSkipped;
				}
				DeActivate();
			}
		}
	}
	else {
		while (m_nextEvent < m_numEvents) {
			cScriptedEvent* event = m_events[m_nextEvent];
			m_nextEvent++;
			event->Execute();
		}
		DeActivate();
	}
}

// Case-insensitive name compare: both characters are read first, then upper-cased in place (the
// original loads both bytes before either test; a by-value upper-case helper loads the second later).
static inline int NameEq(const char* p_a, const char* p_b)
{
	for (int j = 0; j < 0x80; j++) {
		char a = p_a[j];
		char b = p_b[j];
		if (a >= 'a' && a <= 'z') {
			a &= 0xdf;
		}
		if (b >= 'a' && b <= 'z') {
			b &= 0xdf;
		}
		if (a != b) {
			return 0;
		}
		if (p_a[j] == 0) {
			break;
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x47f820
cEventList* cEventList::Create(sFileName& p_name)
{
	if (p_name.m_name[0] == '\0') {
		return 0;
	}

	for (int i = 0; i < cEventList::m_numLoaded; i++) {
		if (NameEq(p_name.m_name, cEventList::m_pEventTable[i]->m_name.m_name)) {
			return cEventList::m_pEventTable[i];
		}
	}

	cEventList* scene = new cEventList(p_name);
	scene->GetControl().SetNoAutoDelete(1);
	scene->InitialiseObject();
	scene->GetControl().SetUpdateSleep(1);

	cEventList::m_pEventTable[cEventList::m_numLoaded] = scene;
	cEventList::m_numLoaded++;
	return scene;
}

// FUNCTION: LEGORACERS2 0x47f910
void cEventList::Destroy(sFileName& p_name)
{
	if (p_name.m_name[0] != '\0') {
		cEventList* scene = cEventList::m_pEventTable[cEventList::m_numLoaded - 1];
		if (!NameEq(p_name.m_name, scene->m_name.m_name) && cMemorySystem::GetMemorySys()->m_engineShutDown == 0) {
			return;
		}

		scene->ShutDownObject();
		delete scene;
		cEventList::m_numLoaded--;
	}
}

// FUNCTION: LEGORACERS2 0x47f990
cEventList* cEventList::GetEventList(const char* p_name)
{
	for (int i = 0; i < cEventList::m_numLoaded; i++) {
		if (strcmp(cEventList::m_pEventTable[i]->m_scriptName.m_name, p_name) == 0) {
			return cEventList::m_pEventTable[i];
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x47fa00
void cEventList::Activate(cLegoRacer* p_target, int p_a)
{
	if (m_jumpPointWorld != 0) {
		gTheGameManager.m_pFoyerManager->ActivateJumpPointScript(m_jumpPointWorld);
		return;
	}

	if (p_target->m_racerType == 1) {
		m_state = tEventListStateActive;
		m_racer = p_target;
		m_racerMode = p_target->m_mode;
		m_nextEvent = 0;
		m_fastForwardState = tFastForwardOff;
		m_result = 0;
		m_skipArmed = 0;
		SetSpeed(1.0f);
		cLegoSkeleton* model = ((cLegoNormalRacer*) p_target)->m_pMiniFig->m_body;
		m_actors->SetSkeleton(model);
		model->GetControl().SetPhysicsSleep(1);
		cCinematicDirector* state = cCinematicDirector::Instance();
		int viewport = gpRaceData->m_racerData[m_racer->m_racerID].m_camera;
		m_viewportState = state->GetViewportState(viewport);
		if (m_hasCarPosition != 0) {
			gTheGameManager.m_pHUDManager->SetHUDArrowEnabled(p_target, 0);
			float startTime;
			if (p_a != 0) {
				startTime = g_unk0x533338;
			}
			else {
				startTime = -g_unk0x5332d8;
			}

			m_time = startTime;
			p_target->SetIgnoreControllerInputs(1);
			p_target->StopPlayerMoving(1);
			p_target->BeginCutScene();
		}
		else {
			m_time = 0;
			Start();
		}

		cTriggerManager::Instance()->GetControl().SetRenderSleep(1);
		gTheGameManager.m_pMenuManager->FinishMenu(1);
		gTheGameManager.m_pNPCTextManager->RemoveNPCText();
		cEventList::m_bAnyScriptActive = 1;
		GetControl().SetUpdateSleep(0);
	}
}

// FUNCTION: LEGORACERS2 0x47fb70
void cEventList::DeActivate()
{
	FlushPositionEvents();
	int player = gpRaceData->m_racerData[m_racer->m_racerID].m_camera;
	cCinematicDirector::Instance()->SetViewportState(player, m_viewportState);
	gTheGameManager.m_pNPCTextManager->RemoveNPCText();
	End();
	cSplineLinker** overlay = m_overlays;
	for (int i = 2; i != 0; i--, overlay++) {
		(*overlay)->StopMotion();
	}

	if (m_racer->m_camera != 0) {
		m_racer->m_snapCamera = 1;
	}

	SetSpeed(1.0f);
	if (m_hasCarPosition != 0) {
		m_racer->SetIgnoreControllerInputs(0);
		m_racer->StopPlayerMoving(0);
		m_racer->FreezePlayer(0);
		m_racer->EndCutScene();
		if (m_result == tEventListResultSkipped || m_result == tEventListResultNo || m_fadeIn != 0) {
			gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(tScreenFadeIn, 0);
		}

		if (m_hasFigPosition != 0) {
			m_racer->GetCurrentMobile()->GetControl().SetPhysicsSleep(0);
			if (m_racerMode != tRacerModeOnFoot) {
				((cLegoNormalRacer*) m_racer)->SetModeDriving();
			}
			else {
				OnFootHack(m_racer);
			}

			if (m_savePositions != 0) {
				m_racer->SetPosition(m_savedPosition, 1);
				m_racer->SetOrientation(m_savedOrientation, 1);
			}
		}
	}

	gTheGameManager.m_pHUDManager->SetHUDArrowEnabled(m_racer, 1);
	cTriggerManager::Instance()->SetFFEffectEnabled(0);
	m_state = tEventListStateInactive;
	cTriggerManager::Instance()->GetControl().SetRenderSleep(0);
	cEventList::m_bAnyScriptActive = 0;
	GetControl().SetUpdateSleep(1);
}

// FUNCTION: LEGORACERS2 0x47fd10
void cEventList::Start()
{
	int i;
	cScriptActor* actor = m_actors;
	for (i = 0; i < m_actorCount; i++, actor++) {
		actor->StartScript();
	}

	int id = gpRaceData->m_racerData[m_racer->m_racerID].m_camera;
	cCinematicDirector::Instance()->SetViewportState(id, tViewportExternal);
	for (i = 0; i < 2; i++) {
		m_linkerSpeeds[i] = 0.0f;
	}
	for (i = 0; i < 2; i++) {
		m_overlays[i]->GetControl().SetUpdateSleep(0);
	}
}

// FUNCTION: LEGORACERS2 0x47fda0
void cEventList::End()
{
	int i;
	cScriptActor* actor = &m_actors[m_actorCount - 1];
	for (i = 0; i < m_actorCount; i++, actor--) {
		actor->EndScript();
	}

	for (i = 0; i < 2; i++) {
		m_overlays[i]->GetControl().SetUpdateSleep(1);
	}
}

// FUNCTION: LEGORACERS2 0x47fe00
void cEventList::UpdateActors(float p_time)
{
	cScriptActor* actor = m_actors;
	for (int i = 0; i < m_actorCount; i++, actor++) {
		actor->Update(p_time);
	}
}

// FUNCTION: LEGORACERS2 0x47fe40
void cEventList::StartSound(int p_slot) const
{
	m_sounds[p_slot].m_sound->StartSound();
}

// FUNCTION: LEGORACERS2 0x47fe60
void cEventList::ProcessFastForward(float& p_time)
{
	float u;
	float t;
	float f;
	float q;
	unsigned int bit = FUN_inline_SecondaryManager()->m_pControls->ReadButtons() & 1;
	switch (m_fastForwardState) {
	case tFastForwardOff:
		if (bit != 0) {
			m_fastForwardState = tFastForwardPressed;
			m_fastForwardTime = 0;
		}

		break;
	case tFastForwardPressed:
		if (bit == 0) {
			m_fastForwardState = tFastForwardOff;
			return;
		}

		u = m_fastForwardTime;
		u += p_time;
		m_fastForwardTime = u;
		if (u > g_unk0x5332dc) {
			m_fastForwardState = tFastForwardOn;
			m_fastForwardTime = 0;
			cTriggerManager::Instance()->SetFFEffectEnabled(1);
		}

		break;
	case tFastForwardOn:
		if (bit == 0) {
			m_fastForwardState = tFastForwardOff;
			cTriggerManager::Instance()->SetFFEffectEnabled(0);
			SetSpeed(1.0f);
			return;
		}

		t = m_fastForwardTime;
		t += p_time;
		m_fastForwardTime = t;
		if (t < g_ffRampTime) {
			f = t / g_ffRampTime;
			f *= g_ffMaxSpeed - 1.0f;
			f += 1.0f;
		}
		else {
			f = g_ffMaxSpeed;
		}

		p_time = f * p_time;
		SetSpeed(f);
		break;
	}
}

// FUNCTION: LEGORACERS2 0x47ff90
void cEventList::SetSpeed(float p_speed)
{
	int i;
	m_speed = p_speed;
	int id = gpRaceData->m_racerData[m_racer->m_racerID].m_camera;
	cCinematicDirector::Instance()->SetViewportReplaySpeed(id, p_speed);
	cScriptActor::m_Speed = p_speed;
	for (i = 0; i < m_soundCount; i++) {
		m_sounds[i].m_sound->SetPitch(p_speed);
	}

	cTriggerManager::Instance()->SetFFSoundPitch(p_speed);
	gTheGameManager.m_pNPCTextManager->SetTimerSpeed(p_speed);
	for (i = 0; i < 2; i++) {
		m_overlays[i]->SetDistOffsetReal(m_linkerSpeeds[i] * m_speed);
	}

	gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->m_speed = p_speed;
}

// FUNCTION: LEGORACERS2 0x480060
void cEventList::EnterYesNoState()
{
	sPoint pos;
	pos.Set(0.5f, 0.65f);
	FUN_inline_SecondaryManager()->StartYesNoSubMenu(pos, 0, -1, -1, -1, -1);
	m_state = tEventListStateYesNo;
	m_unk0xa2c.FUN_inline_Clear();
	cTriggerManager::Instance()->SetFFEffectEnabled(0);
	m_fastForwardState = tFastForwardOff;
	SetSpeed(1.0f);
	gTheGameManager.m_pNPCTextManager->SetTimerSpeed(0.0f);
}

// FUNCTION: LEGORACERS2 0x4800f0
void cEventList::EnterSparkyMenuState()
{
	FUN_inline_SecondaryManager()->StartMenu(tMenuSparkyFoyer);
	m_state = tEventListStateSparkyMenu;
	cTriggerManager::Instance()->SetFFEffectEnabled(0);
	m_fastForwardState = tFastForwardOff;
	SetSpeed(1.0f);
	gTheGameManager.m_pNPCTextManager->SetTimerSpeed(0.0f);
}

// FUNCTION: LEGORACERS2 0x480140
void cEventList::StartSplineLinker(int p_index, cGeneralMobile* p_a, cSpline* p_b, int p_c, float p_duration)
{
	if (p_duration != 0.0f) {
		m_linkerSpeeds[p_index] = p_duration;
		m_overlays[p_index]->StartMotion(p_b, p_a, p_c, p_duration * m_speed);
	}
	else {
		m_overlays[p_index]->StopMotion();
	}
}

// FUNCTION: LEGORACERS2 0x4801a0
cObject* cEventList::GetActorSkeleton(int p_actor) const
{
	return (cObject*) m_actors[p_actor].m_owner;
}

// FUNCTION: LEGORACERS2 0x4801c0
int cEventList::IsRunning() const
{
	if (m_state == tEventListStateStart || m_state == tEventListStateActive || m_state == tEventListStateYesNo
		|| m_state == tEventListStateSparkyMenu) {
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4801e0
unsigned int cEventList::GetTriggerObject()
{
	unsigned int index = m_validTriggerObject;
	if (index <= 12) {
		return (unsigned int) m_actors[index].m_owner;
	}

	return index;
}

// FUNCTION: LEGORACERS2 0x480200
int cEventList::HasValidTriggerObject() const
{
	return m_validTriggerObject != 0;
}

// FUNCTION: LEGORACERS2 0x480210
void cEventList::PushEvents(float p_after, float p_delta)
{
	int i = FindEventWithTime(p_after);
	if (i != -1) {
		int j = i;
		if (i < m_numEvents) {
			cScriptedEvent** event = &m_events[i];
			do {
				cScriptedEvent* entry = *event;
				j++;
				event++;
				float time = entry->m_time;
				entry->SetTime(time + p_delta);
			} while (j < m_numEvents);
		}
	}

	m_endTime = p_delta + m_endTime;
}

// The event time is written through cScriptedEvent's setter: the vtable load for Stretch stays below the store
// (a direct member store lets the compiler hoist it above).
// FUNCTION: LEGORACERS2 0x480270
void cEventList::StretchEvents(float p_from, float p_to, float p_new)
{
	int i = FindEventWithTime(p_from);
	if (i != -1) {
		cScriptedEvent* event = m_events[i];
		cScriptedEvent** slot = &m_events[i];
		float scale = (p_new - p_from) / (p_to - p_from);
		float time = event->m_time;
		while (time < p_to) {
			event->SetTime((time - p_from) * scale + p_from);
			event->Stretch(scale);
			i++;
			slot++;
			if (i >= m_numEvents) {
				return;
			}

			event = *slot;
			time = event->m_time;
		}
	}
}

// FUNCTION: LEGORACERS2 0x480300
int cEventList::FindEventWithTime(float p_time)
{
	int n = m_numEvents;
	int i;
	for (i = 0; i < n; i++) {
		if (m_events[i]->m_time >= p_time) {
			return i;
		}
	}

	return -1;
}

// FUNCTION: LEGORACERS2 0x480340
void OnFootHack(cLegoRacer* p_target)
{
	((cLegoNormalRacer*) p_target)->m_pMiniFig->m_body->m_pAnimMaster->InitAnimIntoSlot("RUN_LOOP", 1);
}
