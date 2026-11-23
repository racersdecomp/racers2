#include "speedconv.h"
#include "battlemanager.h"
#include "maths.h"

// Derived constants of this unit (loaded from this unit's .rdata, not folded). They come before the
// "noname" / 1 / 0.5 / 1 / 0.25 initialisers of gamestatics.h, which a header below pulls in.
// GLOBAL: LEGORACERS2 0x52f428
static const float g_bmEight = 0.8f;
// GLOBAL: LEGORACERS2 0x554258
static float g_bmBlend = g_bmEight * 3.0f - g_bmEight;
// GLOBAL: LEGORACERS2 0x52f42c
static const float g_bmQuarter = 0.25f;
// GLOBAL: LEGORACERS2 0x554250
static float g_bmInvQuarter = 1.0f / g_bmQuarter;

#include "aiinput.h"
#include "aisupervisor.h"
#include "controller.h"
#include "hudwidget.h" // cSecondaryManager, cHudView
#include "gamemanager.h"
#include "gamestatics.h"
#include "gamenet.h"
#include "hud.h"
#include "legocar.h"
#include "pickupmanager.h"
#include "soundmanager.h"
#include "terrain.h"
#include "textpair.h"
#include "stubs.h"

// Unit 0x405f50 - 0x4069c0: the Battle Manager (cBattleManager). The unit starts with maths.h's
// g_twoPi initialiser (0x405f50) and compiler-generated initialisers of derived constants
// (0x405f70, 0x405fa0, 0x405ff0, 0x406020: 0x554258 = 0.8 * 3 - 0.8, 0x554250 = 1 / 0.25,
// 0x554254 = 1 / 0.5, 0x55425c = 1 / (the constant at 0x52f434)), none of which this unit reads
// (not reproduced), and the "noname" name initialiser 0x405fc0 / 0x405fd0. Float constants in the
// 0x52f4xx block are written as literals.

// The players of the round (gpRaceData + 0x28) are the AI / driver objects (aisupervisor.h).
static inline cLegoRacer* FUN_inline_Player(int p_index)
{
	return (cLegoRacer*) gpRaceData->m_players[p_index];
}

// The player's id in the network session (0x5c) and its mode (0x6c; 1 = local winner marker).
static inline int FUN_inline_PlayerId(cLegoRacer* p_player)
{
	return *(int*) ((char*) p_player + 0x5c);
}

static inline int FUN_inline_PlayerKind(cLegoRacer* p_player)
{
	return *(int*) ((char*) p_player + 0x6c);
}

// FUNCTION: LEGORACERS2 0x406040
cBattleManager::cBattleManager(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0), m_state(8)
{
}

// SYNTHETIC: LEGORACERS2 0x406080
// cBattleManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4060a0
cBattleManager::~cBattleManager()
{
}

// FUNCTION: LEGORACERS2 0x4060b0
int cBattleManager::VTable0x18(float p_dt)
{
	int i;
	int count;

	p_dt = p_dt + m_time;
	m_time = p_dt;

	switch (m_state) {
	case 0:
		FUN_inline_GetFrameTimer()->ResetTimer(0);
		g_unk0x5543f8.ReinitialiseObjectsAndManagers();
		if (gpRaceData->m_unk0x00 == 2) {
			gpNetworkManager->VTable0x84(1);
		}

		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			g_unk0x5543f8.SetHumanInputRecorded((cGmPlayerObj*) gpRaceData->m_players[i], 1);
			FUN_inline_Player(i)->FreezePlayer(1);
			m_slots[i].m_score = 100.0f;
			m_slots[i].m_out = 0;
			m_slots[i].m_rank = 1;
		}

		m_nextScore = -1000.0f;
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			if (FUN_inline_Player(i)->m_unk0x68 == 1) {
				g_unk0x554480->GetHUDForRacer((cHudCar*) gpRaceData->m_players[i]);
			}
		}

		FUN_004af2f0(1)->VTable0x2c(0);
		g_unk0x5543f8.SetCamerasActive();
		m_state = 1;
		m_time = 0.0f;
		g_unk0x554470->m_unk0x8c->FUN_00423a30(0x153, &sVec2(0.5f, 0.5f), 0.8f);
		g_unk0x5543f8.PlayMusic(1, 1);
		FUN_inline_GetFrameTimer()->ResetTimer(0);
		break;
	case 1:
		UpdateBattleInfo();
		if (m_time >= 5.0f) {
			m_time = 0.0f;
			m_state = 2;
			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				FUN_inline_Player(i)->FreezePlayer(0);
				g_unk0x554470->m_unk0x8c->FUN_00423a30(0x154, &sVec2(0.5f, 0.5f), 0.8f);
			}

			g_unk0x5543f8.PlayMusic(1, 2);
			gpInputSystem->VTable0x00(1);
		}

		break;
	case 2:
		if (p_dt >= 1.0f) {
			m_time = 0.0f;
			m_state = 3;
			g_unk0x554470->m_unk0x8c->End();
		}

		// fall through
	case 3:
		count = 0;
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			if (FUN_inline_Player(i)->m_unk0xdc != 1) {
				if (m_slots[i].m_out == 0) {
					m_slots[i].m_out = 1;
					m_slots[i].m_score = m_nextScore;
					m_nextScore = m_nextScore + 100.0f;
					FUN_inline_Player(i)->SetRacerControl(2);
					g_unk0x5543f8.SetHumanInputRecorded((cGmPlayerObj*) gpRaceData->m_players[i], 0);
					if ((FUN_inline_Session()->m_serverState >= 7 && FUN_inline_Session()->m_serverState < 10) ||
						(FUN_inline_Session()->m_clientState >= 9 && FUN_inline_Session()->m_clientState < 12)) {
						FUN_inline_Session()->NetworkRacerFinished(FUN_inline_PlayerId(FUN_inline_Player(i)));
					}
				}

				count++;
			}
		}

		UpdateBattleInfo();
		if (count >= gpRaceData->m_numPlayers - 1) {
			m_state = 4;
			m_time = 0.0f;
			gpInputSystem->VTable0x00(0);
			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				if (m_slots[i].m_out == 0) {
					FUN_inline_Player(i)->SetRacerControl(2);
					g_unk0x5543f8.SetHumanInputRecorded((cGmPlayerObj*) gpRaceData->m_players[i], 0);
				}
			}

			if (gpRaceData->m_unk0x00 != 2) {
				float y = 0.25f;
				if (m_slots[0].m_out != 0) {
					y = 0.75f;
				}
				g_unk0x554470->m_unk0x8c->FUN_00423a30(0x210, &sVec2(0.5f, y), 0.8f);
				return 1;
			}

			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				if (FUN_inline_PlayerKind(FUN_inline_Player(i)) == 1) {
					count = i;
				}
			}

			FUN_inline_Session()->NetworkRacerFinished(FUN_inline_PlayerId(FUN_inline_Player(count)));
			if (m_slots[count].m_out != 0) {
				g_unk0x554470->m_unk0x8c->FUN_00423a30(0x211, &sVec2(0.5f, 0.5f), 0.8f);
			}
			else {
				g_unk0x554470->m_unk0x8c->FUN_00423a30(0x210, &sVec2(0.5f, 0.5f), 0.8f);
			}

			if (FUN_inline_Session()->m_mode == 1) {
				m_state = 5;
			}
		}

		break;
	case 5:
		if (FUN_inline_Session()->CanEndRace() != 0) {
			m_time = 0.0f;
			m_state = 4;
			gpInputSystem->VTable0x00(0);
		}

		break;
	case 4:
		if (p_dt >= 5.0f) {
			if (gpRaceData->m_unk0x00 == 2) {
				if (FUN_inline_Session()->m_mode == 2) {
					m_state = 7;
					m_time = 0.0f;
					break;
				}

				m_state = 6;
				m_time = 0.0f;
				break;
			}

			m_state = 6;
			m_time = 0.0f;
		}

		break;
	case 6:
		if (CheckHumanRacersForButtonPress(-1) != 0) {
			g_unk0x554470->m_unk0x8c->End();
			g_unk0x554480->ClearAllHUDs();
			g_unk0x554470->StartMenu(tMenuPostRace);
			m_state = 7;
			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				FUN_inline_Player(i)->FreezePlayer(1);
			}
		}

		break;
	}

	return 1;
}

// Scores the players (life ratio of the cars still in) and ranks them best first.
// FUNCTION: LEGORACERS2 0x406710
void cBattleManager::UpdateBattleInfo()
{
	int i;
	int j;
	int rank;
	int best;
	int found;
	float top;

	for (i = 0; i < gpRaceData->m_numPlayers; i++) {
		m_slots[i].m_rank = -1;
		if (m_slots[i].m_out == 0) {
			cLegoCar* car = (cLegoCar*) FUN_inline_Player(i)->m_unk0x1e8;
			m_slots[i].m_score = car->m_unk0x2bc / car->m_unk0x2b0;
		}
	}

	rank = 1;
	while (1) {
		best = 0;
		found = 0;
		top = -1100.0f;
		for (j = 0; j < gpRaceData->m_numPlayers; j++) {
			if (m_slots[j].m_rank < 0 && top < m_slots[j].m_score) {
				top = m_slots[j].m_score;
				best = j;
				found = 1;
			}
		}

		if (!found) {
			break;
		}

		m_slots[best].m_rank = rank;
		rank++;
	}
}

// FUNCTION: LEGORACERS2 0x4067e0
cHudCar* cBattleManager::FUN_004067e0(cObject* p_car)
{
	cHudCar* other = 0;

	for (int i = 0; i < gpRaceData->m_numPlayers; i++) {
		if ((cObject*) gpRaceData->m_players[i] != p_car) {
			other = (cHudCar*) gpRaceData->m_players[i];
		}
	}

	return other;
}

// FUNCTION: LEGORACERS2 0x406810
int cBattleManager::CheckHumanRacersForButtonPress(int p_mask)
{
	for (int i = 0; i < gpRaceData->m_numPlayers; i++) {
		if (gpRaceData->m_slots[i].m_unk0x0c == 1) {
			sAIInput* input = ((cLegoRacer*) gpRaceData->m_players[i])->GetControlData(1);
			if (p_mask & ((input->m_unk0x00 << 8) | input->m_flags)) {
				return 1;
			}
		}
	}

	return g_unk0x554470->GetButtonPressed(1);
}

// FUNCTION: LEGORACERS2 0x406880
void cBattleManager::EndBattle(int p_flag)
{
	int i;

	g_unk0x554470->m_unk0x8c->End();
	g_unk0x554480->ClearAllHUDs();
	if (gpRaceData->m_unk0x00 == 2) {
		gpNetworkManager->VTable0x84(0);
	}

	for (i = 0; i < gpRaceData->m_numPlayers; i++) {
		FUN_inline_Player(i)->VTable0x70();
		FUN_inline_Player(i)->FreezePlayer(1);
	}

	m_state = 8;
	g_unk0x5544a4->DeActivateAllWeapons();
	if (p_flag != 0) {
		g_unk0x5543f8.DestroyTrack();
	}

	g_unk0x5543f8.StopMusic();
}

// FUNCTION: LEGORACERS2 0x406930
void cBattleManager::RestartBattle()
{
	EndBattle(0);
	m_state = 0;
	FUN_004af2f0(1)->VTable0x50(2);
}

// FUNCTION: LEGORACERS2 0x406960
void cBattleManager::QuitBattle()
{
	EndBattle(1);
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
}

// FUNCTION: LEGORACERS2 0x406980
int cBattleManager::FUN_00406980(cObject* p_car)
{
	for (int i = 0; i < gpRaceData->m_numPlayers; i++) {
		if ((cObject*) gpRaceData->m_players[i] == p_car) {
			return m_slots[i].m_rank;
		}
	}

	return 0;
}
