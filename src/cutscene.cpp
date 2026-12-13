#include "speedconv.h"
#include "hud.h"
#include "gamestatics.h"
#include "startlights.h"
#include "cutscene.h"
#include "unk554470.h"
#include "unk5544a8.h"
#include "event.h"
#include "animmaster.h"
#include "foyerhotspot.h"
#include "unk5331f0.h"

#include "unk447190.h"
#include "eventlist.h"
#include "splinelinker.h"
#include "carbuilderwheel.h"

// Overlay object (0xc0 bytes) held at 0xa1c / 0xa20; constructed from a static description.
class cUnk0x4d6b00 : public cObject {
public:
	cUnk0x4d6b00(sObjectDesc* p_desc);
	// = cSplineLinker (splinelinker.h, engine)
	void SetDistOffsetReal(float p_a) { ((cSplineLinker*) this)->SetDistOffsetReal(p_a); }
	void StartMotion(cSpline* p_a, cGeneralMobile* p_b, int p_c, float p_d)
	{
		((cSplineLinker*) this)->StartMotion((cSplineObject*) p_a, (cGeneralMobile*) p_b, p_c, p_d);
	}
	void StopMotion() { ((cSplineLinker*) this)->StopMotion(); }
};

#include <string.h>

// ci-ui merge: views of other units forward inline to the real classes.
#include "inputstate.h"
#include "gameflow.h"
#include "memmanager.h"
#include "soundmanager.h"
#include "gamemanager.h"



// Compiler-generated: the maths.h 2 pi initialiser (0x47ee30/0x47ee40, 0x572f24), a "noname"
// String24 global (0x47ee50/0x47ee60), four float globals computed at start-up (0x47ee70 -
// 0x47ef10) and the static description below (0x47ef30/0x47ef40).

// Description the object is constructed with. (A macro only so that reccmp's GLOBAL parser sees
// the variable name last on the line.)
// GLOBAL: LEGORACERS2 0x572de0
sInitCObject g_unk0x572de0 = sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888));

// GLOBAL: LEGORACERS2 0x5332d8
extern const float g_unk0x5332d8 = 0.5f;

// GLOBAL: LEGORACERS2 0x5332dc
extern const float g_unk0x5332dc = 0.25f;

// GLOBAL: LEGORACERS2 0x5332e0
extern const float g_unk0x5332e0 = 1.25f;

// GLOBAL: LEGORACERS2 0x5332e4
extern const float g_unk0x5332e4 = 3.0f;

// GLOBAL: LEGORACERS2 0x533338
extern const float g_unk0x533338 = -1.0f / 30.0f;

// At most 64 entries: this unit's start-up globals follow at 0x572f1c (startlights.h RS_PowerBias), 0x572f20 and
// 0x572f24 (2 pi).
// GLOBAL: LEGORACERS2 0x572e1c
cEventList* cEventList::m_pEventTable[64];

// PS2 cEventList statics of Scripted Event List.cpp (moved from eventlist.cpp, gtu1).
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
	: cObject(7, (sObjectDesc*) &g_unk0x572de0, 0), m_state(0), m_validTriggerObject(0), m_actorCount(0), m_soundCount(0),
	  m_numEvents(0), m_endTime(0), m_unk0x9c8(1), m_unk0x9cc(1), m_unk0x9e8(0), m_unk0x9ec(0), m_unk0x9f0(0),
	  m_unk0xa2c(), m_name(p_name), m_unk0xac0("noname"), m_unk0xad8(0), m_unk0xadc(0)
{
}

// SYNTHETIC: LEGORACERS2 0x47f080
// cEventList::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x47f0a0
cEventList::~cEventList()
{
}

// The description of the two overlay objects (a cSplineLinker's sSplineLinkerDesc, 0x84 bytes), a static of the
// initialiser built by one constructor call: type 10, "NoName", everything else empty. The two names that overlay
// the placement are by-value parameters (each temporary is copied into the parameter, then into the static).
// SIZE 0x84
struct sCutsceneOverlayDesc {
	sCutsceneOverlayDesc(const sInitCObject& p_head, String24 p_unk0x34, String24 p_unk0x4c)
		: m_head(p_head), m_unk0x34(p_unk0x34), m_unk0x4c(p_unk0x4c), m_unk0x64(0.0f), m_unk0x68(1), m_actors(0.0f),
		  m_actorCount(0.0f), m_unk0x74(0.0f), m_unk0x78(0.0f), m_unk0x7c(0.0f), m_unk0x80(0)
	{
	}
	~sCutsceneOverlayDesc() {}

	sInitCObject m_head; // 0x00
	String24 m_unk0x34;        // 0x34
	String24 m_unk0x4c;        // 0x4c (covers sSplineLinkerDesc's 0x5c and 0x60)
	float m_unk0x64;          // 0x64
	int m_unk0x68;            // 0x68
	float m_actors;          // 0x6c
	float m_actorCount;          // 0x70
	float m_unk0x74;          // 0x74
	float m_unk0x78;          // 0x78
	float m_unk0x7c;          // 0x7c
	int m_unk0x80;            // 0x80
};

// Initialise: create the 12 camera rigs and the two overlays, build the event list and prepare
// the events (events of type 2 after the others).
// FUNCTION: LEGORACERS2 0x47f0b0
void cEventList::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		m_actors = new cScriptActor[12];

		// The guard of s_desc.
		// static local at 0x572ddc (not a reccmp GLOBAL: D8)
		// ?$S23@?4??InitialiseObject@cEventList@@UAEXXZ@4EA

		// static local at 0x572d58 (not a reccmp GLOBAL: D8)
		// ?s_desc@?4??InitialiseObject@cEventList@@UAEXXZ@4UsCutsceneOverlayDesc@@A
		static sCutsceneOverlayDesc s_desc(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
										   String24(g_unk0x553888), String24(g_unk0x553888));

		int i;
		for (i = 0; i < 2; i++) {
			m_overlays[i] = (cUnk0x4d6b00*) new cSplineLinker((sSplineLinkerDesc*) &s_desc);
			m_overlays[i]->InitialiseObject();
			m_overlays[i]->m_flags.FUN_inline_SetFlag(4);
		}

		if (gpRaceData->m_adventureMode != 0 || cGameManager::GetGameState() == tGSBonus) {
			Build();
		}

		for (i = 0; i < m_numEvents; i++) {
			if (m_events[i]->m_type != 2) {
				m_events[i]->Initialise();
			}
		}

		for (i = 0; i < m_numEvents; i++) {
			if (m_events[i]->m_type == 2) {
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

// The sound manager (FUN_004af2f0(1)); slot 0x3c releases a slot's handle.
class cUnk0x4af2f0Cutscene {
public:
	virtual void VTable0x00();
	virtual void Suspend();
	virtual void IsSuspended();
	virtual void Restore();
	virtual void GetQuality();
	virtual void SetQuality();
	virtual void CreateSoundSample();
	virtual void UpdateSoundSystem();
	virtual void MasterSetVolume();
	virtual void MasterGetVolume();
	virtual void MasterSetReverb();
	virtual void MasterPauseSounds();
	virtual void MasterStopSounds();
	virtual void SfxAddSound();
	virtual void UpLoadAllSounds();
	virtual void SfxRemoveSound(cSoundVoice* p_sound);
};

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

	cUnk0x4af2f0Cutscene* sound = (cUnk0x4af2f0Cutscene*) cSoundInterface::GetSoundSystem(1);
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
	case 1:
		Start();
		m_state = 2;
		gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(2, 0);
		return 1;
	case 2:
		return ProcessStateActive(p_time);
	case 3:
		return ProcessStateYesNo(p_time);
	case 4:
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
			if (m_unk0x9f0 != 0) {
				Vector* pos = m_unk0x60->GetPosition();
				m_unk0x9f4 = *pos;
				Quaternion* rot = m_unk0x60->GetOrientation();
				m_unk0xa00 = *rot;
			}

			m_unk0x60->SetPosition(m_unk0x9d4->m_pos, 0);
			m_unk0x60->SetOrientation(m_unk0x9d4->m_rot, 0);
			m_unk0x60->FreezePlayer(1);
			if (m_unk0x9ec != 0) {
				if (m_unk0x64 != 2) {
					((cLegoNormalRacer*) m_unk0x60)->SetModeStanding();
				}

				cCutsceneNode* node = (cCutsceneNode*) m_unk0x60->GetCurrentMobile();
				node->m_inner.SetPos(&m_unk0x9e4->m_pos);
				node->m_inner.SetRot(&m_unk0x9e4->m_rot);
				node->m_flags.FUN_inline_SetFlag(2);
			}

			gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(1, 0);
			m_state = 1;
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
	cSecondaryManager* state = FUN_inline_Unk554470();
	if (state->IsYesNoSubMenuActive() == 0) {
		if (state->GetLastYesNoSubMenuResult() != 0) {
			m_state = 2;
			m_unk0xa3c = 2;
		}
		else {
			m_unk0xa3c = 3;
			DeActivate();
		}

		gTheGameManager.m_pNPCTextManager->SetTimerSpeed(1.0f);
	}

	return 1;
}

static inline int FUN_inline_GetState(cSecondaryManager* p_state)
{
	return p_state->m_secState;
}

// FUNCTION: LEGORACERS2 0x47f6a0
int cEventList::ProcessStateSparkyMenu(float p_time)
{
	UpdateActors(p_time);
	cSecondaryManager* manager = FUN_inline_Unk554470();
	if (manager->m_secState != tSSMenu && manager->m_secState != tSSLoad && manager->m_secState != tSSSave) {
		m_state = 2;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x47f6e0
void cEventList::FlushPositionEvents()
{
	while (m_nextEvent < m_numEvents) {
		cEvent* event = m_events[m_nextEvent];
		if (event->m_type == 5) {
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
			cEvent* event = m_events[m_nextEvent];
			if (event->m_time > m_time) {
				break;
			}

			event->Execute();
			m_nextEvent++;
		}

		if (m_unk0x9c8) {
			unsigned int buttons = FUN_inline_Unk554470()->m_pControls->ReadButtons() & 0x202;
			if (!buttons && !m_unk0x9d0) {
				m_unk0x9d0 = 1;
			}
			else if (buttons && m_unk0x9d0) {
				if (!m_unk0xa3c) {
					m_unk0xa3c = 1;
				}
				DeActivate();
			}
		}
	}
	else {
		while (m_nextEvent < m_numEvents) {
			cEvent* event = m_events[m_nextEvent];
			m_nextEvent++;
			event->Execute();
		}
		DeActivate();
	}
}

// Case-insensitive name compare: both characters are read first, then upper-cased in place (the
// original loads both bytes before either test; a by-value upper-case helper loads the second later).
static inline int FUN_inline_NameEq(const char* p_a, const char* p_b)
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
		if (FUN_inline_NameEq(p_name.m_name, cEventList::m_pEventTable[i]->m_name.m_name)) {
			return cEventList::m_pEventTable[i];
		}
	}

	cEventList* scene = new cEventList(p_name);
	scene->m_flags.FUN_inline_Or(0x400000);
	scene->InitialiseObject();
	scene->m_flags.FUN_inline_SetFlag(4);

	cEventList::m_pEventTable[cEventList::m_numLoaded] = scene;
	cEventList::m_numLoaded++;
	return scene;
}

// FUNCTION: LEGORACERS2 0x47f910
void cEventList::Destroy(sFileName& p_name)
{
	if (p_name.m_name[0] != '\0') {
		cEventList* scene = cEventList::m_pEventTable[cEventList::m_numLoaded - 1];
		if (!FUN_inline_NameEq(p_name.m_name, scene->m_name.m_name) && cMemorySystem::GetMemorySys()->m_engineShutDown == 0) {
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
		if (strcmp((const char*) cEventList::m_pEventTable[i]->m_unk0xac0.m_name, p_name) == 0) {
			return cEventList::m_pEventTable[i];
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x47fa00
void cEventList::Activate(cLegoRacer* p_target, int p_a)
{
	if (m_unk0xadc != 0) {
		gTheGameManager.m_pFoyerManager->ActivateJumpPointScript(m_unk0xadc);
		return;
	}

	if (p_target->m_unk0x64 == 1) {
		m_state = 2;
		m_unk0x60 = p_target;
		m_unk0x64 = p_target->m_unk0xdc;
		m_nextEvent = 0;
		m_unk0xa10 = 0;
		m_unk0xa3c = 0;
		m_unk0x9d0 = 0;
		SetSpeed(1.0f);
		cObject* model = ((cLegoNormalRacer*) p_target)->m_unk0x1f4->m_unk0x64;
		m_actors->SetSkeleton((cSkeleton*) model);
		model->m_flags.FUN_inline_SetFlag(2);
		cCinematicDirector* state = cCinematicDirector::Instance();
		int viewport = FUN_inline_Players()[m_unk0x60->m_unk0x58].m_unk0x5c;
		m_unk0x5c = state->GetViewportState(viewport);
		if (m_unk0x9e8 != 0) {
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

		cTriggerManager::Instance()->m_flags.FUN_inline_SetFlagNotify(8);
		gTheGameManager.m_pMenuManager->FinishMenu(1);
		gTheGameManager.m_pNPCTextManager->RemoveNPCText();
		cEventList::m_bAnyScriptActive = 1;
		m_flags.FUN_inline_ClearFlag(4);
	}
}

// FUNCTION: LEGORACERS2 0x47fb70
void cEventList::DeActivate()
{
	FlushPositionEvents();
	int player = FUN_inline_Players()[m_unk0x60->m_unk0x58].m_unk0x5c;
	cCinematicDirector::Instance()->SetViewportState(player, m_unk0x5c);
	gTheGameManager.m_pNPCTextManager->RemoveNPCText();
	End();
	cUnk0x4d6b00** overlay = m_overlays;
	for (int i = 2; i != 0; i--, overlay++) {
		(*overlay)->StopMotion();
	}

	if (m_unk0x60->m_unk0xa8 != 0) {
		m_unk0x60->m_unk0xac = 1;
	}

	SetSpeed(1.0f);
	if (m_unk0x9e8 != 0) {
		m_unk0x60->SetIgnoreControllerInputs(0);
		m_unk0x60->StopPlayerMoving(0);
		m_unk0x60->FreezePlayer(0);
		m_unk0x60->EndCutScene();
		if (m_unk0xa3c == 1 || m_unk0xa3c == 3 || m_unk0x9cc != 0) {
			gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(2, 0);
		}

		if (m_unk0x9ec != 0) {
			m_unk0x60->GetCurrentMobile()->m_flags.FUN_inline_ClearFlag(2);
			if (m_unk0x64 != 2) {
				((cLegoNormalRacer*) m_unk0x60)->SetModeDriving();
			}
			else {
				OnFootHack(m_unk0x60);
			}

			if (m_unk0x9f0 != 0) {
				m_unk0x60->SetPosition(m_unk0x9f4, 1);
				m_unk0x60->SetOrientation(m_unk0xa00, 1);
			}
		}
	}

	gTheGameManager.m_pHUDManager->SetHUDArrowEnabled(m_unk0x60, 1);
	cTriggerManager::Instance()->SetFFEffectEnabled(0);
	m_state = 0;
	cTriggerManager::Instance()->m_flags.FUN_inline_ClearFlagNotify(8);
	cEventList::m_bAnyScriptActive = 0;
	m_flags.FUN_inline_SetFlag(4);
}

// FUNCTION: LEGORACERS2 0x47fd10
void cEventList::Start()
{
	int i;
	cScriptActor* actor = m_actors;
	for (i = 0; i < m_actorCount; i++, actor++) {
		actor->StartScript();
	}

	int id = FUN_inline_Players()[m_unk0x60->m_unk0x58].m_unk0x5c;
	cCinematicDirector::Instance()->SetViewportState(id, 2);
	for (i = 0; i < 2; i++) {
		m_unk0xa24[i] = 0.0f;
	}
	for (i = 0; i < 2; i++) {
		m_overlays[i]->m_flags.FUN_inline_ClearFlag(4);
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
		m_overlays[i]->m_flags.FUN_inline_SetFlag(4);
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
	unsigned int bit = FUN_inline_Unk554470()->m_pControls->ReadButtons() & 1;
	switch (m_unk0xa10) {
	case 0:
		if (bit != 0) {
			m_unk0xa10 = 1;
			m_unk0xa18 = 0;
		}

		break;
	case 1:
		if (bit == 0) {
			m_unk0xa10 = 0;
			return;
		}

		u = m_unk0xa18;
		u += p_time;
		m_unk0xa18 = u;
		if (u > g_unk0x5332dc) {
			m_unk0xa10 = 2;
			m_unk0xa18 = 0;
			cTriggerManager::Instance()->SetFFEffectEnabled(1);
		}

		break;
	case 2:
		if (bit == 0) {
			m_unk0xa10 = 0;
			cTriggerManager::Instance()->SetFFEffectEnabled(0);
			SetSpeed(1.0f);
			return;
		}

		t = m_unk0xa18;
		t += p_time;
		m_unk0xa18 = t;
		if (t < g_unk0x5332e0) {
			f = t / g_unk0x5332e0;
			f *= g_unk0x5332e4 - 1.0f;
			f += 1.0f;
		}
		else {
			f = g_unk0x5332e4;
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
	m_unk0xa14 = p_speed;
	int id = FUN_inline_Players()[m_unk0x60->m_unk0x58].m_unk0x5c;
	cCinematicDirector::Instance()->SetViewportReplaySpeed(id, p_speed);
	cScriptActor::m_Speed = p_speed;
	for (i = 0; i < m_soundCount; i++) {
		m_sounds[i].m_sound->SetPitch(p_speed);
	}

	cTriggerManager::Instance()->SetFFSoundPitch(p_speed);
	gTheGameManager.m_pNPCTextManager->SetTimerSpeed(p_speed);
	for (i = 0; i < 2; i++) {
		m_overlays[i]->SetDistOffsetReal(m_unk0xa24[i] * m_unk0xa14);
	}

	gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->m_speed = p_speed;
}

// FUNCTION: LEGORACERS2 0x480060
void cEventList::EnterYesNoState()
{
	float pos[2];
	pos[0] = 0.5f;
	pos[1] = 0.65f;
	FUN_inline_Unk554470()->StartYesNoSubMenu(*(const sVec2*) pos, 0, -1, -1, -1, -1);
	m_state = 3;
	m_unk0xa2c.FUN_inline_Clear();
	cTriggerManager::Instance()->SetFFEffectEnabled(0);
	m_unk0xa10 = 0;
	SetSpeed(1.0f);
	gTheGameManager.m_pNPCTextManager->SetTimerSpeed(0.0f);
}

// FUNCTION: LEGORACERS2 0x4800f0
void cEventList::EnterSparkyMenuState()
{
	FUN_inline_Unk554470()->StartMenu(tMenuSparkyFoyer);
	m_state = 4;
	cTriggerManager::Instance()->SetFFEffectEnabled(0);
	m_unk0xa10 = 0;
	SetSpeed(1.0f);
	gTheGameManager.m_pNPCTextManager->SetTimerSpeed(0.0f);
}

// FUNCTION: LEGORACERS2 0x480140
void cEventList::StartSplineLinker(int p_index, cGeneralMobile* p_a, cSpline* p_b, int p_c, float p_duration)
{
	if (p_duration != 0.0f) {
		m_unk0xa24[p_index] = p_duration;
		m_overlays[p_index]->StartMotion(p_b, p_a, p_c, p_duration * m_unk0xa14);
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
	if (m_state == 1 || m_state == 2 || m_state == 3 || m_state == 4) {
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
			cEvent** event = &m_events[i];
			do {
				cEvent* entry = *event;
				j++;
				event++;
				float time = entry->m_time;
				entry->FUN_inline_SetTime(time + p_delta);
			} while (j < m_numEvents);
		}
	}

	m_endTime = p_delta + m_endTime;
}

// The event time is written through cEvent's setter: the vtable load for Stretch stays below the store
// (REF-1; a direct member store lets c2 hoist it above).
// FUNCTION: LEGORACERS2 0x480270
void cEventList::StretchEvents(float p_from, float p_to, float p_new)
{
	int i = FindEventWithTime(p_from);
	if (i != -1) {
		cEvent* event = m_events[i];
		cEvent** slot = &m_events[i];
		float scale = (p_new - p_from) / (p_to - p_from);
		float time = event->m_time;
		while (time < p_to) {
			event->FUN_inline_SetTime((time - p_from) * scale + p_from);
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
	((cLegoNormalRacer*) p_target)->m_unk0x1f4->m_unk0x64->m_unk0x1e4->InitAnimIntoSlot("RUN_LOOP", 1);
}
