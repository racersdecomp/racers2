#include "speedconv.h"
#include "gamestatics.h"
#include "foyer.h"

#include "controller.h"
#include "foyerhotspot.h"
#include "cutscene.h"
#include "startlights.h"
#include "gameview.h" // cUnk0x5544a0
#include "aisupervisor.h" // cLegoRacer
#include "unk554470.h"
#include "inputstate.h"
#include "screenprinter.h"
#include "secondaryfxmanager.h"

#include "unk679e34.h"

// Starts a screen fade (inline: the by-value float parameter is the original's fld / fstp copy). op64: was the
// static member FUN_inline_SetMode; UNSURE-NAME, possibly one header inline shared with bonusgame.cpp.
inline void FadeScreen(int p_mode, float p_time)
{
	((cUnk0x478bc0*) gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades)->ScreenFade(p_mode, p_time);
}
#include "window.h"
#include "objflags.h"
#include "gameprogress.h"
#include "soundmanager.h"
#include "gameflow.h"

#include <stdio.h>
#include <string.h>


// The foyer target is the cutscene target (cutscene.h), which forwards to the AI object.

// Static initialisers: 0x43a0e0 (2 pi, from maths.h), 0x43a100 (NoName), 0x43a120 - 0x43a1b0
// (float globals), 0x43a1e0 (the factory) and 0x43b1d0 (g_zeroVec). The matching jmp thunks
// (0x43a0d0 ...) are compiler generated.

// Unit-local constants (.rdata 0x530c60 - 0x530c78; 0x530c64 / 0x530c68 hold speedconv.h's 2.2374 and 3.6, which
// no code of the original reads: hdr12 triref).

// GLOBAL: LEGORACERS2 0x541c0c
const char* const g_unk0x541c0c[5] = {"jump short", "jump full", "go away", "no jump", "defeat bosses"};

// GLOBAL: LEGORACERS2 0x541c20
const char* const g_unk0x541c20[5] = {"sandy", "arctic", "dino", "lom", "cc"};

// GLOBAL: LEGORACERS2 0x541c34
const char* const g_unk0x541c34[5] = {"sandy island", "arctic", "adventurers", "mars", "carcraze"};

// GLOBAL: LEGORACERS2 0x541c48
const char* const g_unk0x541c48[4] = {"workmanchallenge", "postmanchallenge", "firemanchallenge",
									  "policemanchallenge"};

// GLOBAL: LEGORACERS2 0x541c58
const char* const g_unk0x541c58[4] = {"workman2", "postman", "fireman", "policeman"};

// The tables above are declared before g_unk0x530c7c: the strings of data initialisers are emitted in reverse
// declaration order, and the original has g_unk0x530c7c's strings first (D14).

// (rt10) Keep this float directly before g_unk0x530c7c, as in the original: 0x43b1f0's 1-based index into the
// name table compiles to [c_unk0x530c78 + 4 * k], and the hook harness redirects that operand by the object it
// points at (with MF_IntoRunTime there it read the original's 0x541c0c table and crashed hooked runs).
// GLOBAL: LEGORACERS2 0x530c78
const float c_unk0x530c78 = 0.7f;

// Names for the jump point script paths (0x43aec0) and the characters (0x43b1f0), in .rdata.
// GLOBAL: LEGORACERS2 0x530c7c
const char* const g_unk0x530c7c[8] = {"intro3_workman2pos", "default_workman2pos", "intro3_postmanpos",
									  "default_postmanpos", "intro3_firemanpos", "default_firemanpos",
									  "intro3_policemanpos", "default_policemanpos"};

// Which character is where, by foyer state: (position name index, challenge visible) pairs.
// GLOBAL: LEGORACERS2 0x530c9c
const int AllStates[8][8] = {{0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {1, 0, 1, 0, 1, 0, 1, 0},
								 {2, 1, 0, 0, 0, 0, 0, 0}, {2, 1, 2, 1, 0, 0, 0, 0}, {2, 1, 2, 1, 2, 1, 0, 0},
								 {2, 1, 2, 1, 2, 1, 2, 1}, {2, 1, 2, 1, 2, 1, 2, 1}};

// GLOBAL: LEGORACERS2 0x56cb90
cRegisterFoyerStartPos g_foyerStartPosFactory = cRegisterFoyerStartPos("cFoyerStartPos");

// FUNCTION: LEGORACERS2 0x43a2a0
int cFoyerStartPos::GetObjectSize()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x43a2b0
void cFoyerStartPos::InitialiseObject()
{
	if (gTheGameManager.m_pFoyerManager) {
		gTheGameManager.m_pFoyerManager->RegisterStartPos(this);
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x43a2d0
void cFoyerStartPos::ShutDownObject()
{
	if (gTheGameManager.m_pFoyerManager) {
		gTheGameManager.m_pFoyerManager->UnregisterStartPos(this);
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x43a2f0
cFoyerManager::cFoyerManager(sObjectDesc* p_desc)
	: cObject(tGeneral, p_desc, 0), m_state(tFoyerStateNone), m_nextState(tFoyerStateNone), m_unk0x60(-1), m_unk0x64(0), m_hasPos(0),
	  m_unk0xe0(-1), m_unk0xe4(0), m_unk0xe8(0), m_unk0x150(0), m_unk0x154(-1)
{
	int i;
	for (i = 0; i < 13; i++) {
		m_hotSpots[i] = 0;
	}

	for (i = 0; i < 13; i++) {
		m_startPos[i] = 0;
	}

	cEventList** jump = &m_jumps[0][0];
	for (i = 0; i < 25; i++) {
		jump[i] = 0;
	}
}

// SYNTHETIC: LEGORACERS2 0x43a390
// cFoyerManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x43a3b0
cFoyerManager::~cFoyerManager()
{
}

// FUNCTION: LEGORACERS2 0x43a3c0
void cFoyerManager::InitialiseObject()
{
	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x43a3d0
void cFoyerManager::Begin()
{
	m_state = tFoyerStateStart;
	m_unk0xe4 = m_unk0xe8;
	m_unk0xe8 = 0;
	FadeScreen(2, c_unk0x530c78);
}

// FUNCTION: LEGORACERS2 0x43a410
void cFoyerManager::RegisterHotSpot(const cFoyerHotSpot* p_spot)
{
	m_hotSpots[p_spot->m_index] = (cFoyerHotSpot*) p_spot;
}

// FUNCTION: LEGORACERS2 0x43a420
void cFoyerManager::UnregisterHotSpot(const cFoyerHotSpot* p_spot)
{
	m_hotSpots[p_spot->m_index] = 0;
}

// FUNCTION: LEGORACERS2 0x43a440
void cFoyerManager::RegisterStartPos(const cFoyerStartPos* p_pos)
{
	int slot = p_pos->m_slot;
	if (slot >= 0 && slot < 13) {
		m_startPos[slot] = (cFoyerStartPos*) p_pos;
	}
}

// FUNCTION: LEGORACERS2 0x43a460
void cFoyerManager::UnregisterStartPos(const cFoyerStartPos* p_pos)
{
	int slot = p_pos->m_slot;
	if (slot >= 0 && slot < 13) {
		m_startPos[slot] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43a480
int cFoyerManager::UpdateObject(float p_time)
{
	switch (m_state) {
	case tFoyerStateStart: {
		m_unk0x60 = -1;
		int slot;
		if (gpRaceData->m_adventureMode != 0 && m_unk0xe4 == 0) {
			slot = gTheGameManager.m_pStoryManager->m_unk0x1df0;
		}
		else {
			slot = 8;
		}

		cFoyerStartPos* start = m_startPos[slot];
		((cLegoRacer*) m_unk0x64)->SetPosition(start->m_pos, 1);
		((cLegoRacer*) m_unk0x64)->SetOrientation(start->m_rot, 1);
		gTheGameManager.m_pHUDManager->GetHUDForRacer(m_unk0x64);
		SetTargetPos(1);
		m_unk0x150 = 0;
		cStoryManager* save = gTheGameManager.m_pStoryManager;
		int scene = save->GetJumpPointScript(gpRaceData->m_worldID);
		m_unk0x154 = scene;
		if (scene != -1) {
			if (scene == 0xc) {
				m_unk0x150 = (cEventList*) cEventList::GetEventList("foyer_intro");
			}
			else if (scene == 0xd) {
				m_unk0x150 = (cEventList*) cEventList::GetEventList("world_completed");
			}
			else {
				m_unk0x150 = (cEventList*) cEventList::GetEventList(g_progressScriptNames[scene].m_name);
			}
			if (m_unk0x150) {
				m_unk0x150->Activate(m_unk0x64, 1);
				m_state = tFoyerStateScript;
				SetTargetPos(0);
			}
			else {
				m_unk0x154 = -1;
			}
		}

		if (m_unk0x150 == 0) {
			m_state = tFoyerStateIdle;
		}

		cSoundInterface::GetSoundSystem(1)->MasterPauseSounds(0);
		gTheGameManager.PlayMusic(tMusicFoyer, 1);
		gpInputSystem->SwitchAllForceFeedback(1);
		SetBossGate();
		if (gpRaceData->m_worldID == 0) {
			SetChallengePositions(gTheGameManager.m_pStoryManager->m_unk0x1de4);
		}

		FUN_inline_GetFrameTimer()->ResetTimer(0);
		return 1;
	}
	case tFoyerStateIdle: {
		int spot = -1;
		for (int i = 0; i < 13; i++) {
			if (m_hotSpots[i]) {
				if (m_hotSpots[i]->CheckObjectActivation(*(((cLegoRacer*) m_unk0x64)->GetPosition()))) {
					spot = m_hotSpots[i]->m_index;
					break;
				}
			}
		}

		if (m_unk0x60 != spot) {
			switch (spot) {
			case 0:
			case 1:
			case 2:
			case 3:
			case 4: {
				cTrackLockData bits = gTheGameManager.m_pStoryManager->m_raceBits;
				if (bits.IsTrackUnlocked(gpRaceData->m_worldID, spot + 1) || gpRaceData->m_adventureMode == 0) {
					GoToRace(spot + 1);
				}
				break;
			}
			case 5:
				break;
			case 6:
				break;
			case 7:
				break;
			case 8: {
				int index = gTheGameManager.m_pStoryManager->GetStartOfFoyerScript(0);
				cEventList* scene = m_jumps[0][index - 7]; // GetStartOfFoyerScript returns 7 - 11
				if (scene) {
					scene->Activate(m_unk0x64, 1);
					m_unk0x154 = index;
					m_unk0x150 = scene;
					m_state = tFoyerStateScript;
					SetTargetPos(0);
				}
				break;
			}
			default:
				gTheGameManager.m_tools.m_pScreenPrinter->ClearString(0);
			}
		}

		m_unk0x60 = spot;
		return 1;
	}
	case tFoyerStateScript: {
		if (m_unk0x150->IsRunning()) {
			break;
		}

		cEventList* scene = m_unk0x150;
		m_unk0x150 = 0;
		switch (m_unk0x154) {
		case 3:
		case 4:
		case 5:
		case 6:
			GoToRace(m_unk0x154 - 2);
			break;
		case 7:
		case 8: {
			int result = scene->m_unk0xa3c;
			if (result == 2) {
				GoToWorld(m_unk0x60 - 8);
			}
			else if (result == 3) {
				gTheGameManager.m_pStoryManager->AtJumpPointNotTeleporting();
				m_state = tFoyerStateIdle;
			}
			else {
				SetTargetPos(1);
				m_state = tFoyerStateIdle;
			}
			break;
		}
		case 9:
		case 10:
		case 11:
			gTheGameManager.m_pStoryManager->AtJumpPointNotTeleporting();
			m_state = tFoyerStateIdle;
			break;
		default:
			m_state = tFoyerStateIdle;
			SetTargetPos(1);
			if (gpRaceData->m_worldID == 0) {
				SetChallengePositions(m_unk0x154 + 1);
			}
		}

		if (m_unk0x150 == 0) {
			m_unk0x154 = -1;
			return 1;
		}
		break;
	}
	case tFoyerStateFade:
		if (*(int*) gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades == 0) {
			m_state = m_nextState;
			m_nextState = tFoyerStateNone;
			return 1;
		}
		break;
	case tFoyerStateStartRace: {
		EndFoyer();
		gpRaceData->m_raceType = tRaceTypeAdventureRace;
		FUN_inline_Unk554470()->SetRaceData();
		int next = gpRaceData->m_worldID;
		gTheGameManager.m_gameState = tGSDestroyWorld;
		gTheGameManager.m_waiting = 0;
		gTheGameManager.m_nextWorld = next;
		return 1;
	}
	case tFoyerStateTeleport:
		EndFoyer();
		gTheGameManager.m_pStoryManager->TeleportToWorld(m_unk0xe0);
		m_unk0xe0 = -1;
		return 1;
	case tFoyerStateStartBonus: {
		EndFoyer();
		gpRaceData->m_raceType = tRaceTypeBonusGame;
		FUN_inline_Unk554470()->SetRaceData();
		int next = gpRaceData->m_worldID;
		gTheGameManager.m_gameState = tGSDestroyWorld;
		gTheGameManager.m_waiting = 0;
		gTheGameManager.m_nextWorld = next;
		return 1;
	}
	case tFoyerStatePrompt: {
		unsigned int buttons = FUN_inline_Unk554470()->m_pControls->ReadButtons() & 0x202;
		m_unk0x158 = m_unk0x158 - p_time;
		if (m_unk0x158 < 0.0f || buttons != 0) {
			gTheGameManager.m_pNPCTextManager->RemoveNPCText();
			FreezePlayers(0);
			m_state = tFoyerStateIdle;
		}
		break;
	}
	case tFoyerStateQuit:
		EndFoyer();
		if (m_unk0xe4 == 0 && m_unk0xe8 == 0) {
			gTheGameManager.m_gameState = tGSDestroyWorld;
			gTheGameManager.m_waiting = 0;
			return 1;
		}

		int next = gpRaceData->m_worldID;
		gTheGameManager.m_gameState = tGSDestroyWorld;
		gTheGameManager.m_waiting = 0;
		gTheGameManager.m_nextWorld = next;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x43aa60
void cFoyerManager::EndFoyer()
{
	gTheGameManager.StopMusic();
	gpInputSystem->SwitchAllForceFeedback(0);
	m_unk0x64->FreezePlayer(1);
	gTheGameManager.m_pHUDManager->ClearAllHUDs();
	gTheGameManager.DestroyFoyer();
	m_state = tFoyerStateNone;
}

// FUNCTION: LEGORACERS2 0x43aab0
void cFoyerManager::QuitFoyer()
{
	DoScreenFade(tFoyerStateQuit);
}

// FUNCTION: LEGORACERS2 0x43aac0
void cFoyerManager::GoToWorld(int p_a)
{
	m_state = tFoyerStateTeleport;
	m_unk0xe0 = p_a;
	gTheGameManager.m_pStoryManager->m_unk0x1df0 = gpRaceData->m_worldID + 8;
}

// FUNCTION: LEGORACERS2 0x43aaf0
void cFoyerManager::GoToRace(int p_raceNumber)
{
	gpRaceData->m_trackID = p_raceNumber;
	if (gpRaceData->m_worldID) {
		DoScreenFade(tFoyerStateStartRace);
		gTheGameManager.m_pStoryManager->m_unk0x1df0 = p_raceNumber - 1;
	} else {
		m_state = tFoyerStateStartRace;
		gTheGameManager.m_pStoryManager->m_unk0x1df0 = p_raceNumber - 1;
	}
}

// FUNCTION: LEGORACERS2 0x43ab40
void cFoyerManager::GoToBonus(int p_a, int p_b)
{
	gpRaceData->m_trackID = p_a + 1;
	DoScreenFade(tFoyerStateStartBonus);
	gTheGameManager.m_pStoryManager->m_unk0x1df0 = p_b + 5;
}

// FUNCTION: LEGORACERS2 0x43ab70
void cFoyerManager::DoScreenFade(eFoyerStateType p_nextState)
{
	m_state = tFoyerStateFade;
	m_nextState = p_nextState;
	FadeScreen(3, c_unk0x530c78);
}

// FUNCTION: LEGORACERS2 0x43aba0
void cFoyerManager::FreezePlayers(int p_freeze)
{
	for (int i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		m_unk0x64->FreezePlayer(p_freeze);
	}

	SetTargetPos(p_freeze == 0);
}

// FUNCTION: LEGORACERS2 0x43abf0
int cFoyerManager::GetTargetPos(Vector& p_out)
{
	if (!m_hasPos) {
		return 0;
	}

	p_out = m_pos;
	return 1;
}

// FUNCTION: LEGORACERS2 0x43ac30
void cFoyerManager::SetTargetPos(int p_a)
{
	int other;
	if (gpRaceData->m_adventureMode != 0 && m_unk0xe4 == 0) {
		if (p_a != 0) {
			m_hasPos = 1;
			gTheGameManager.m_pStoryManager->GetFoyerTarget(*(eStoryScript*) &p_a, other);
			if (p_a != -1) {
				SetFoyerTargetTrigger(p_a);
				return;
			}

			if (other != -1) {
				SetFoyerTargetHotSpot(other);
				return;
			}
		}

		m_hasPos = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43acb0
void cFoyerManager::SetFoyerTargetTrigger(int p_index)
{
	if (p_index >= 0 && p_index <= 6) {
		cPositionalObj* object = (cPositionalObj*) cObject::GetcObject(g_progressScriptNames[p_index], 1, 0);
		if (object) {
			m_pos = object->m_pos;
			m_hasPos = 1;
		} else {
			m_hasPos = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x43ad10
void cFoyerManager::SetFoyerTargetHotSpot(int p_index)
{
	cFoyerHotSpot* spot = m_hotSpots[p_index];
	if (spot) {
		m_pos = spot->m_pos;
		m_hasPos = 1;
	} else {
		m_hasPos = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43ad60
void cFoyerManager::LoadJumpPointScripts(int p_set)
{
	int count = p_set ? 1 : 5;
	sFileName name;
	for (int i = 0; i < count; i++) {
		if (i != p_set) {
			int jumpCount = 1;
			if (p_set == 0) {
				jumpCount = 5;
				if (i != 4) {
					jumpCount = 4;
				}
			}

			for (int j = 0; j < jumpCount; j++) {
				GetJumpPointScriptFileName(name, p_set, i, j);
				m_jumps[i][j] = cEventList::Create(name);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x43ae20
void cFoyerManager::DestroyJumpPointScripts(int p_set)
{
	sFileName name;
	int setCount = p_set ? 1 : 5;
	for (int i = setCount - 1; i >= 0; i--) {
		if (i != p_set) {
			for (int j = 4; j >= 0; j--) {
				if (m_jumps[i][j]) {
					GetJumpPointScriptFileName(name, p_set, i, j);
					cEventList::Destroy(name);
					m_jumps[i][j] = 0;
				}
			}
		}
	}
}

// Builds the path of the jump point script for a world, area and jump kind.
// FUNCTION: LEGORACERS2 0x43aec0
void cFoyerManager::GetJumpPointScriptFileName(sFileName& p_out, int p_set, int p_world, int p_jump)
{
	char levelName[0x40];
	if (FUN_004b4a60("/levelname")) {
		GetForceFeedbackDevice("/levelname", levelName, 0x40);
		if (strcmp(levelName, "geoff#\\default world") == 0) {
			sprintf(p_out.m_name, "Game Data\\scripts\\%s\\Default Jump Point\\%s %s.txt", g_unk0x541c34[p_set],
					g_unk0x541c20[p_world], g_unk0x541c0c[p_jump]);
			return;
		}
	}

	sprintf(p_out.m_name, "Game Data\\scripts\\%s\\Jump Point\\%s %s.txt", g_unk0x541c34[p_set], g_unk0x541c20[p_world],
			g_unk0x541c0c[p_jump]);
}

// FUNCTION: LEGORACERS2 0x43afb0
void cFoyerManager::NotifyScriptHasStarted(int p_trigger)
{
	if (p_trigger != -1) {
		m_unk0x150 = (cEventList*) cEventList::GetEventList(g_progressScriptNames[p_trigger].m_name);
		if (m_unk0x150) {
			m_unk0x154 = p_trigger;
			m_state = tFoyerStateScript;
			SetTargetPos(0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43b000
void cFoyerManager::ActivateJumpPointScript(int p_world)
{
	int trigger = gTheGameManager.m_pStoryManager->GetStartOfFoyerScript(p_world);
	cEventList* cutscene = m_jumps[p_world][trigger - 7]; // GetStartOfFoyerScript returns 7 - 11
	if (cutscene) {
		if (!cutscene->IsRunning()) {
			cutscene->Activate(m_unk0x64, 1);
			m_unk0x154 = trigger;
			m_unk0x150 = cutscene;
			m_state = tFoyerStateScript;
			SetTargetPos(0);
			m_unk0x60 = p_world + 8;
		}
	}
}

// FUNCTION: LEGORACERS2 0x43b070
void cFoyerManager::SetBossGate()
{
	if (gpRaceData->m_worldID != 0 && m_unk0xe4 == 0) {
		cStoryManager* save = gTheGameManager.m_pStoryManager;
		cObject* barrier = cObject::GetcObject(String24("boss_barrier"), 0, 0);
		cObject* barrier2 = cObject::GetcObject(String24("boss_barrier2"), 0, 0);
		if (save->m_raceBits.IsTrackUnlocked(gpRaceData->m_worldID, 5)) {
			if (barrier) {
				barrier->m_flags.FUN_inline_SetFlagNotify(8);
				FUN_004b9830((cCollisionObject*) barrier->m_pPhysicsObject->GetCollisionObject());
			}

			if (barrier2) {
				barrier2->m_flags.FUN_inline_ClearFlagNotify(8);
				FUN_004b9850(barrier2->m_pPhysicsObject->GetCollisionObject());
			}
		} else {
			if (barrier2) {
				barrier2->m_flags.FUN_inline_SetFlagNotify(8);
				FUN_004b9830((cCollisionObject*) barrier2->m_pPhysicsObject->GetCollisionObject());
			}

			if (barrier) {
				barrier->m_flags.FUN_inline_ClearFlagNotify(8);
				FUN_004b9850(barrier->m_pPhysicsObject->GetCollisionObject());
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x56cb80
const sFoyerVec3Zero g_unk0x56cb80;

// FUNCTION: LEGORACERS2 0x43b1f0
void cFoyerManager::SetChallengePositions(int p_state)
{
	const int* entry = AllStates[p_state];
	for (int i = 0; i < 4; i++) {
		cFoyerNode* character = (cFoyerNode*) cObject::GetcObject(String24(g_unk0x541c58[i]), 1, 0);
		cObject* challenge = cObject::GetcObject(String24(g_unk0x541c48[i]), 1, 0);
		int slot = entry[i * 2];
		if (slot != 0) {
			// The name table g_unk0x530c7c starts one entry after c_unk0x530c78; the entry is never 0 here (1-based).
			// The original addresses it as 0x530c78 + 4 * (entry + index). (rt10) Indexing through
			// &c_unk0x530c78 only worked hooked (redirected to the original's .rdata): the standalone exe has no
			// table after its float and crashed on a garbage name when a saved game with progress was continued.
			String24 name(g_unk0x530c7c[slot + i * 2 - 1]);
			cPosRotObject* spot = (cPosRotObject*) cObject::GetcObject(name, 1, 0);
			character->m_inner.SetPos(&spot->m_pos);
			character->m_inner.SetRot(&spot->m_rot);
		} else {
			character->m_inner.SetPos(&g_unk0x56cb80);
		}

		unsigned int hidden = entry[i * 2 + 1] == 0;
		if (((challenge->m_flags.FUN_inline_Bits() >> 2) & 1) != hidden) {
			challenge->m_flags.FUN_inline_SetBits(((hidden & 1) << 2) | (challenge->m_flags.FUN_inline_Bits() & ~4u));
		}
	}

	if (p_state == 1) {
		cStoryManager* story = gTheGameManager.m_pStoryManager;
		if (story->m_raceBits.HasWorldBeenVisited(0)) {
			cEventList* scene = (cEventList*) cEventList::GetEventList("intro");
			cFoyerNode* node = (cFoyerNode*) scene->GetActorSkeleton(1);
			cPosRotObject* spot = (cPosRotObject*) cObject::GetcObject(String24("intro2_sparkypos"), 1, 0);
			node->m_inner.SetPos(&spot->m_pos);
			node->m_inner.SetRot(&spot->m_rot);
		}
	}
}
