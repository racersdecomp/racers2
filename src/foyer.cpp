#include "speedconv.h"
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

inline void cFoyerManager::FUN_inline_SetMode(int p_mode, float p_time)
{
	((cUnk0x478bc0*) g_unk0x5544a0->m_unk0x58)->ScreenFade(p_mode, p_time);
}
#include "unk679e34.h"
#include "window.h"

#include <stdio.h>
#include <string.h>

inline unsigned int cUnk0x42b330::ReadButtons() { return ((cSecondaryControls*) this)->ReadButtons(); }

// The foyer target is the cutscene target (cutscene.h), which forwards to the AI object.
inline void cFoyerTarget::FreezePlayer(int p_a) { ((cCutsceneTarget*) this)->FreezePlayer(p_a); }

// Static initialisers: 0x43a0e0 (2 pi, from maths.h), 0x43a100 (g_noname), 0x43a120 - 0x43a1b0
// (float globals), 0x43a1e0 (the factory) and 0x43b1d0 (g_zeroVec). The matching jmp thunks
// (0x43a0d0 ...) are compiler generated.

// Unit-local constants (.rdata 0x530c60 - 0x530c78; 0x530c64 / 0x530c68 hold speedconv.h's 2.2374 and 3.6, which
// no code of the original reads: hdr12 triref).
// GLOBAL: LEGORACERS2 0x530c6c
const float c_unk0x530c6c = 0.25f;

// GLOBAL: LEGORACERS2 0x530c70
const float c_unk0x530c70 = 0.8f;

// GLOBAL: LEGORACERS2 0x530c74
const float c_unk0x530c74 = 0.25f;

// GLOBAL: LEGORACERS2 0x541c08
const float c_unk0x541c08 = 0.5f;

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
// points at (with c_unk0x541c08 there it read the original's 0x541c0c table and crashed hooked runs).
// GLOBAL: LEGORACERS2 0x530c78
const float c_unk0x530c78 = 0.7f;

// Names for the jump point script paths (0x43aec0) and the characters (0x43b1f0), in .rdata.
// GLOBAL: LEGORACERS2 0x530c7c
const char* const g_unk0x530c7c[8] = {"intro3_workman2pos", "default_workman2pos", "intro3_postmanpos",
									  "default_postmanpos", "intro3_firemanpos", "default_firemanpos",
									  "intro3_policemanpos", "default_policemanpos"};

// Which character is where, by foyer state: (position name index, challenge visible) pairs.
// GLOBAL: LEGORACERS2 0x530c9c
const int g_unk0x530c9c[8][8] = {{0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {1, 0, 1, 0, 1, 0, 1, 0},
								 {2, 1, 0, 0, 0, 0, 0, 0}, {2, 1, 2, 1, 0, 0, 0, 0}, {2, 1, 2, 1, 2, 1, 0, 0},
								 {2, 1, 2, 1, 2, 1, 2, 1}, {2, 1, 2, 1, 2, 1, 2, 1}};

// This unit's copy of the shared header's "noname" name (the PS2 header static NoName).
// GLOBAL: LEGORACERS2 0x56cbb8
static String24 g_noName = String24("noname");

// GLOBAL: LEGORACERS2 0x56cb7c
float g_unk0x56cb7c = 1.0f / c_unk0x541c08;

// GLOBAL: LEGORACERS2 0x56cbb0
float g_unk0x56cbb0 = 1.0f / c_unk0x530c6c;

// GLOBAL: LEGORACERS2 0x56cbac
float g_unk0x56cbac = c_unk0x530c70 * 3.0f - c_unk0x530c70;

// GLOBAL: LEGORACERS2 0x56cb78
float g_unk0x56cb78 = 1.0f / c_unk0x530c74;

// GLOBAL: LEGORACERS2 0x56cb90
cRegisterFoyerStartPos g_foyerStartPosFactory = cRegisterFoyerStartPos("cFoyerStartPos");

// FUNCTION: LEGORACERS2 0x43a200
cObject* cRegisterFoyerStartPos::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cFoyerStartPos(p_desc);
}

// FUNCTION: LEGORACERS2 0x43a2a0
int cFoyerStartPos::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x43a2b0
void cFoyerStartPos::InitialiseObject()
{
	if (g_unk0x55447c) {
		g_unk0x55447c->FUN_0043a440(this);
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x43a2d0
void cFoyerStartPos::ShutDownObject()
{
	if (g_unk0x55447c) {
		g_unk0x55447c->FUN_0043a460(this);
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x43a2f0
cFoyerManager::cFoyerManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_state(9), m_nextState(9), m_unk0x60(-1), m_unk0x64(0), m_hasPos(0),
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
	m_state = 0;
	m_unk0xe4 = m_unk0xe8;
	m_unk0xe8 = 0;
	FUN_inline_SetMode(2, c_unk0x530c78);
}

// FUNCTION: LEGORACERS2 0x43a410
void cFoyerManager::FUN_0043a410(cFoyerHotSpot* p_spot)
{
	m_hotSpots[p_spot->m_index] = p_spot;
}

// FUNCTION: LEGORACERS2 0x43a420
void cFoyerManager::FUN_0043a420(cFoyerHotSpot* p_spot)
{
	m_hotSpots[p_spot->m_index] = 0;
}

// FUNCTION: LEGORACERS2 0x43a440
void cFoyerManager::FUN_0043a440(cFoyerStartPos* p_pos)
{
	int slot = p_pos->m_slot;
	if (slot >= 0 && slot < 13) {
		m_startPos[slot] = p_pos;
	}
}

// FUNCTION: LEGORACERS2 0x43a460
void cFoyerManager::FUN_0043a460(cFoyerStartPos* p_pos)
{
	int slot = p_pos->m_slot;
	if (slot >= 0 && slot < 13) {
		m_startPos[slot] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43a480
int cFoyerManager::VTable0x18(float p_time)
{
	switch (m_state) {
	case 0: {
		m_unk0x60 = -1;
		int slot;
		if (gpRaceData->m_unk0x04 != 0 && m_unk0xe4 == 0) {
			slot = g_unk0x554484->m_unk0x1df0;
		}
		else {
			slot = 8;
		}

		cFoyerStartPos* start = m_startPos[slot];
		((cLegoRacer*) m_unk0x64)->VTable0x5c(&start->m_pos, 1);
		((cLegoRacer*) m_unk0x64)->VTable0x60(&start->m_rot, 1);
		g_unk0x554480->GetHUDForRacer((cHudCar*) m_unk0x64);
		SetTargetPos(1);
		m_unk0x150 = 0;
		cStoryManager* save = g_unk0x554484;
		int scene = save->FUN_00411a30(gpRaceData->m_unk0x0c);
		m_unk0x154 = scene;
		if (scene != -1) {
			if (scene == 0xc) {
				m_unk0x150 = (cEventList*) FUN_0047f990("foyer_intro");
			}
			else if (scene == 0xd) {
				m_unk0x150 = (cEventList*) FUN_0047f990("world_completed");
			}
			else {
				m_unk0x150 = (cEventList*) FUN_0047f990(g_progressScriptNames[scene].m_name);
			}
			if (m_unk0x150) {
				m_unk0x150->Activate((cCutsceneTarget*) m_unk0x64, 1);
				m_state = 2;
				SetTargetPos(0);
			}
			else {
				m_unk0x154 = -1;
			}
		}

		if (m_unk0x150 == 0) {
			m_state = 1;
		}

		FUN_004af2f0(1)->VTable0x2c(0);
		g_unk0x5543f8.PlayMusic(2, 1);
		gpInputSystem->VTable0x00(1);
		SetBossGate();
		if (gpRaceData->m_unk0x0c == 0) {
			SetChallengePositions(g_unk0x554484->m_unk0x1de4);
		}

		FUN_inline_GetFrameTimer()->ResetTimer(0);
		return 1;
	}
	case 1: {
		int spot = -1;
		for (int i = 0; i < 13; i++) {
			if (m_hotSpots[i]) {
				if (m_hotSpots[i]->FUN_0043c330(((cLegoRacer*) m_unk0x64)->VTable0x54())) {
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
				sRaceBits bits = g_unk0x554484->m_raceBits;
				if (bits.IsTrackUnlocked(gpRaceData->m_unk0x0c, spot + 1) || gpRaceData->m_unk0x04 == 0) {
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
				int index = g_unk0x554484->FUN_00411cb0(0);
				cEventList* scene = m_jumps[0][index - 7]; // FUN_00411cb0 returns 7 - 11
				if (scene) {
					scene->Activate((cCutsceneTarget*) m_unk0x64, 1);
					m_unk0x154 = index;
					m_unk0x150 = scene;
					m_state = 2;
					SetTargetPos(0);
				}
				break;
			}
			default:
				g_unk0x55dfd4->ClearString(0);
			}
		}

		m_unk0x60 = spot;
		return 1;
	}
	case 2: {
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
				FUN_0043aac0(m_unk0x60 - 8);
			}
			else if (result == 3) {
				g_unk0x554484->AtJumpPointNotTeleporting();
				m_state = 1;
			}
			else {
				SetTargetPos(1);
				m_state = 1;
			}
			break;
		}
		case 9:
		case 10:
		case 11:
			g_unk0x554484->AtJumpPointNotTeleporting();
			m_state = 1;
			break;
		default:
			m_state = 1;
			SetTargetPos(1);
			if (gpRaceData->m_unk0x0c == 0) {
				SetChallengePositions(m_unk0x154 + 1);
			}
		}

		if (m_unk0x150 == 0) {
			m_unk0x154 = -1;
			return 1;
		}
		break;
	}
	case 3:
		if (*(int*) g_unk0x5544a0->m_unk0x58 == 0) {
			m_state = m_nextState;
			m_nextState = 9;
			return 1;
		}
		break;
	case 4: {
		EndFoyer();
		gpRaceData->m_unk0x08 = 6;
		FUN_inline_Unk554470()->SetRaceData();
		int next = gpRaceData->m_unk0x0c;
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		g_unk0x554458 = next;
		return 1;
	}
	case 5:
		EndFoyer();
		g_unk0x554484->TeleportToWorld(m_unk0xe0);
		m_unk0xe0 = -1;
		return 1;
	case 6: {
		EndFoyer();
		gpRaceData->m_unk0x08 = 4;
		FUN_inline_Unk554470()->SetRaceData();
		int next = gpRaceData->m_unk0x0c;
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		g_unk0x554458 = next;
		return 1;
	}
	case 7: {
		unsigned int buttons = FUN_inline_Unk554470()->m_unk0x78->ReadButtons() & 0x202;
		m_unk0x158 = m_unk0x158 - p_time;
		if (m_unk0x158 < 0.0f || buttons != 0) {
			g_unk0x554490->FUN_00460070();
			FreezePlayers(0);
			m_state = 1;
		}
		break;
	}
	case 8:
		EndFoyer();
		if (m_unk0xe4 == 0 && m_unk0xe8 == 0) {
			g_unk0x554450 = 2;
			g_unk0x554454 = 0;
			return 1;
		}

		int next = gpRaceData->m_unk0x0c;
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		g_unk0x554458 = next;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x43aa60
void cFoyerManager::EndFoyer()
{
	g_unk0x5543f8.StopMusic();
	gpInputSystem->VTable0x00(0);
	m_unk0x64->FreezePlayer(1);
	g_unk0x554480->ClearAllHUDs();
	g_unk0x5543f8.DestroyFoyer();
	m_state = 9;
}

// FUNCTION: LEGORACERS2 0x43aab0
void cFoyerManager::QuitFoyer()
{
	DoScreenFade(8);
}

// FUNCTION: LEGORACERS2 0x43aac0
void cFoyerManager::FUN_0043aac0(int p_a)
{
	m_state = 5;
	m_unk0xe0 = p_a;
	g_unk0x554484->m_unk0x1df0 = gpRaceData->m_unk0x0c + 8;
}

// FUNCTION: LEGORACERS2 0x43aaf0
void cFoyerManager::GoToRace(int p_a)
{
	gpRaceData->m_unk0x10 = p_a;
	if (gpRaceData->m_unk0x0c) {
		DoScreenFade(4);
		g_unk0x554484->m_unk0x1df0 = p_a - 1;
	} else {
		m_state = 4;
		g_unk0x554484->m_unk0x1df0 = p_a - 1;
	}
}

// FUNCTION: LEGORACERS2 0x43ab40
void cFoyerManager::GoToBonus(int p_a, int p_b)
{
	gpRaceData->m_unk0x10 = p_a + 1;
	DoScreenFade(6);
	g_unk0x554484->m_unk0x1df0 = p_b + 5;
}

// FUNCTION: LEGORACERS2 0x43ab70
void cFoyerManager::DoScreenFade(int p_a)
{
	m_state = 3;
	m_nextState = p_a;
	FUN_inline_SetMode(3, c_unk0x530c78);
}

// FUNCTION: LEGORACERS2 0x43aba0
void cFoyerManager::FreezePlayers(int p_a)
{
	for (int i = 0; i < gpRaceData->m_numPlayers; i++) {
		m_unk0x64->FreezePlayer(p_a);
	}

	SetTargetPos(p_a == 0);
}

// FUNCTION: LEGORACERS2 0x43abf0
int cFoyerManager::GetTargetPos(Vector* p_out)
{
	if (!m_hasPos) {
		return 0;
	}

	*p_out = m_pos;
	return 1;
}

// FUNCTION: LEGORACERS2 0x43ac30
void cFoyerManager::SetTargetPos(int p_a)
{
	int other;
	if (gpRaceData->m_unk0x04 != 0 && m_unk0xe4 == 0) {
		if (p_a != 0) {
			m_hasPos = 1;
			g_unk0x554484->FUN_00411d40(&p_a, &other);
			if (p_a != -1) {
				SetFoyerTargetTrigger(p_a);
				return;
			}

			if (other != -1) {
				FUN_0043ad10(other);
				return;
			}
		}

		m_hasPos = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43acb0
void cFoyerManager::SetFoyerTargetTrigger(int p_i)
{
	if (p_i >= 0 && p_i <= 6) {
		cPositionalObj* object = (cPositionalObj*) FUN_004a37f0(&g_progressScriptNames[p_i], 1, 0);
		if (object) {
			m_pos = object->m_pos;
			m_hasPos = 1;
		} else {
			m_hasPos = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x43ad10
void cFoyerManager::FUN_0043ad10(int p_i)
{
	cFoyerHotSpot* spot = m_hotSpots[p_i];
	if (spot) {
		m_pos = spot->m_pos;
		m_hasPos = 1;
	} else {
		m_hasPos = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43ad60
void cFoyerManager::LoadJumpPointScripts(int p_a)
{
	int count = p_a ? 1 : 5;
	sFileName name;
	for (int i = 0; i < count; i++) {
		if (i != p_a) {
			int n = 1;
			if (p_a == 0) {
				n = 5;
				if (i != 4) {
					n = 4;
				}
			}

			for (int j = 0; j < n; j++) {
				GetJumpPointScriptFileName(&name, p_a, i, j);
				m_jumps[i][j] = FUN_0047f820(name.m_name);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x43ae20
void cFoyerManager::DestroyJumpPointScripts(int p_a)
{
	sFileName name;
	int n = p_a ? 1 : 5;
	for (int i = n - 1; i >= 0; i--) {
		if (i != p_a) {
			for (int j = 4; j >= 0; j--) {
				if (m_jumps[i][j]) {
					GetJumpPointScriptFileName(&name, p_a, i, j);
					FUN_0047f910(name.m_name);
					m_jumps[i][j] = 0;
				}
			}
		}
	}
}

// Builds the path of the jump point script for a world, area and jump kind.
// FUNCTION: LEGORACERS2 0x43aec0
void cFoyerManager::GetJumpPointScriptFileName(sFileName* p_out, int p_a, int p_b, int p_c)
{
	char levelName[0x40];
	if (FUN_004b4a60("/levelname")) {
		FUN_004b4a80("/levelname", levelName, 0x40);
		if (strcmp(levelName, "geoff#\\default world") == 0) {
			sprintf(p_out->m_name, "Game Data\\scripts\\%s\\Default Jump Point\\%s %s.txt", g_unk0x541c34[p_a],
					g_unk0x541c20[p_b], g_unk0x541c0c[p_c]);
			return;
		}
	}

	sprintf(p_out->m_name, "Game Data\\scripts\\%s\\Jump Point\\%s %s.txt", g_unk0x541c34[p_a], g_unk0x541c20[p_b],
			g_unk0x541c0c[p_c]);
}

// FUNCTION: LEGORACERS2 0x43afb0
void cFoyerManager::NotifyScriptHasStarted(int p_i)
{
	if (p_i != -1) {
		m_unk0x150 = (cEventList*) FUN_0047f990(g_progressScriptNames[p_i].m_name);
		if (m_unk0x150) {
			m_unk0x154 = p_i;
			m_state = 2;
			SetTargetPos(0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43b000
void cFoyerManager::ActivateJumpPointScript(int p_i)
{
	int j = g_unk0x554484->FUN_00411cb0(p_i);
	cEventList* cutscene = m_jumps[p_i][j - 7]; // FUN_00411cb0 returns 7 - 11
	if (cutscene) {
		if (!cutscene->IsRunning()) {
			cutscene->Activate((cCutsceneTarget*) m_unk0x64, 1);
			m_unk0x154 = j;
			m_unk0x150 = cutscene;
			m_state = 2;
			SetTargetPos(0);
			m_unk0x60 = p_i + 8;
		}
	}
}

static inline void FUN_inline_Changed(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (!(flags & 8)) {
		flags |= 0x2000000;
	}
}

static inline void FUN_inline_Show(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if ((flags & 8) != 8) {
		flags |= 8;
		FUN_inline_Changed(p_object);
	}
}

static inline void FUN_inline_Hide(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (flags & 8) {
		flags &= ~8;
		FUN_inline_Changed(p_object);
	}
}

// FUNCTION: LEGORACERS2 0x43b070
void cFoyerManager::SetBossGate()
{
	if (gpRaceData->m_unk0x0c != 0 && m_unk0xe4 == 0) {
		cStoryManager* save = g_unk0x554484;
		cObject* barrier = FUN_004a37f0(&String24("boss_barrier"), 0, 0);
		cObject* barrier2 = FUN_004a37f0(&String24("boss_barrier2"), 0, 0);
		if (save->m_raceBits.IsTrackUnlocked(gpRaceData->m_unk0x0c, 5)) {
			if (barrier) {
				FUN_inline_Show(barrier);
				FUN_004b9830((cCollisionObject*) barrier->m_unk0x54->m_unk0x08);
			}

			if (barrier2) {
				FUN_inline_Hide(barrier2);
				FUN_004b9850(barrier2->m_unk0x54->m_unk0x08);
			}
		} else {
			if (barrier2) {
				FUN_inline_Show(barrier2);
				FUN_004b9830((cCollisionObject*) barrier2->m_unk0x54->m_unk0x08);
			}

			if (barrier) {
				FUN_inline_Hide(barrier);
				FUN_004b9850(barrier->m_unk0x54->m_unk0x08);
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x56cb80
sFoyerVec3Zero g_unk0x56cb80;

// FUNCTION: LEGORACERS2 0x43b1f0
void cFoyerManager::SetChallengePositions(int p_a)
{
	const int* entry = g_unk0x530c9c[p_a];
	for (int i = 0; i < 4; i++) {
		cFoyerNode* character = (cFoyerNode*) FUN_004a37f0(&String24(g_unk0x541c58[i]), 1, 0);
		cObject* challenge = FUN_004a37f0(&String24(g_unk0x541c48[i]), 1, 0);
		if (entry[i * 2] != 0) {
			// The name table g_unk0x530c7c starts one entry after c_unk0x530c78; the entry is never 0 here (1-based).
			// The original addresses it as 0x530c78 + 4 * (entry + index). (rt10) Indexing through
			// &c_unk0x530c78 only worked hooked (redirected to the original's .rdata): the standalone exe has no
			// table after its float and crashed on a garbage name when a saved game with progress was continued.
			String24 name(g_unk0x530c7c[entry[i * 2] + i * 2 - 1]);
			cPosRotObject* spot = (cPosRotObject*) FUN_004a37f0(&name, 1, 0);
			character->m_inner.VTable0x20(&spot->m_pos);
			character->m_inner.VTable0x24(&spot->m_rot);
		} else {
			character->m_inner.VTable0x20(&g_unk0x56cb80);
		}

		unsigned int hidden = entry[i * 2 + 1] == 0;
		if (((challenge->m_flags >> 2) & 1) != hidden) {
			challenge->m_flags = ((hidden & 1) << 2) | (challenge->m_flags & ~4u);
		}
	}

	if (p_a == 1) {
		if (g_unk0x554484->m_raceBits.HasWorldBeenVisited(0)) {
			cEventList* scene = (cEventList*) FUN_0047f990("intro");
			cFoyerNode* node = (cFoyerNode*) scene->GetActorSkeleton(1);
			cPosRotObject* spot = (cPosRotObject*) FUN_004a37f0(&String24("intro2_sparkypos"), 1, 0);
			node->m_inner.VTable0x20(&spot->m_pos);
			node->m_inner.VTable0x24(&spot->m_rot);
		}
	}
}
