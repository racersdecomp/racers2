#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"
#include "battlemanager.h"
#include "maths.h"

#include "inputstate.h"
#include "aisupervisor.h"
#include "controller.h"
#include "hudwidget.h" // cSecondaryManager, cCarDisplay
#include "gamemanager.h"
#include "gamenet.h"
#include "hud.h"
#include "legocar.h"
#include "pickupmanager.h"
#include "soundmanager.h"
#include "terrain.h"
#include "textpair.h"
#include "gameflow.h"

// Unit 0x405f50 - 0x4069c0: the Battle Manager (cBattleManager). The unit starts with maths.h's
// DOUBLE_PI initialiser (0x405f50) and compiler-generated initialisers of derived constants
// (0x405f70, 0x405fa0, 0x405ff0, 0x406020: 0x554258 = 0.8 * 3 - 0.8, 0x554250 = 1 / 0.25,
// 0x554254 = 1 / 0.5, 0x55425c = 1 / (the constant at 0x52f434)), none of which this unit reads
// (not reproduced), and the "noname" name initialiser 0x405fc0 / 0x405fd0. Float constants in the
// 0x52f4xx block are written as literals.

// FUNCTION: LEGORACERS2 0x406040
cBattleManager::cBattleManager(sInitBattleManager* p_desc) : cObject(tGeneral, p_desc, 0), m_state(8)
{
}

// SYNTHETIC: LEGORACERS2 0x406080
// cBattleManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4060a0
cBattleManager::~cBattleManager()
{
}

// FUNCTION: LEGORACERS2 0x4060b0
int cBattleManager::UpdateObject(float p_dt)
{
	int i;
	int count;
	int human;

	p_dt = p_dt + m_time;
	m_time = p_dt;

	switch (m_state) {
	case tBattleStateStart:
		FUN_inline_GetLoopTimeController()->ResetTimer(0);
		gTheGameManager.ReinitialiseObjectsAndManagers();
		if (gpRaceData->m_gameType == tGameTypeNetwork) {
			gpNetworkManager->SetBroadcastingControlData(1);
		}

		for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
			gTheGameManager.SetHumanInputRecorded(gpRaceData->m_pRacer[i], 1);
			gpRaceData->FUN_inline_Racer(i)->FreezePlayer(1);
			m_slots[i].m_score = 100.0f;
			m_slots[i].m_out = 0;
			m_slots[i].m_rank = 1;
		}

		m_nextScore = -1000.0f;
		for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
			if (gpRaceData->FUN_inline_Racer(i)->m_racerControl == tRacerControlHuman) {
				gTheGameManager.m_pHUDManager->GetHUDForRacer(gpRaceData->m_pRacer[i]);
			}
		}

		cSoundInterface::GetSoundSystem(1)->MasterPauseSounds(0);
		gTheGameManager.SetCamerasActive();
		m_state = tBattleStateIntro;
		m_time = 0.0f;
		gTheGameManager.m_pSecondaryManager->m_pMessageBox->Begin(0x153, sPoint(0.5f, 0.5f), 0.8f);
		gTheGameManager.PlayMusic(tMusicWorld, 1);
		FUN_inline_GetLoopTimeController()->ResetTimer(0);
		break;
	case tBattleStateIntro:
		UpdateBattleInfo();
		if (m_time >= 5.0f) {
			m_time = 0.0f;
			m_state = tBattleStateWaitToPlay;
			for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
				gpRaceData->FUN_inline_Racer(i)->FreezePlayer(0);
				gTheGameManager.m_pSecondaryManager->m_pMessageBox->Begin(0x154, sPoint(0.5f, 0.5f), 0.8f);
			}

			gTheGameManager.PlayMusic(tMusicWorld, 2);
			gpInputSystem->SwitchAllForceFeedback(1);
		}

		break;
	case tBattleStateWaitToPlay:
		if (p_dt >= 1.0f) {
			m_time = 0.0f;
			m_state = tBattleStatePlaying;
			gTheGameManager.m_pSecondaryManager->m_pMessageBox->End();
		}

		// fall through
	case tBattleStatePlaying:
		count = 0;
		for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
			if (gpRaceData->FUN_inline_Racer(i)->m_mode != 1) {
				if (m_slots[i].m_out == 0) {
					m_slots[i].m_out = 1;
					m_slots[i].m_score = m_nextScore;
					m_nextScore = m_nextScore + 100.0f;
					gpRaceData->FUN_inline_Racer(i)->SetRacerControl(tRacerControlComputer);
					gTheGameManager.SetHumanInputRecorded(gpRaceData->m_pRacer[i], 0);
					if ((FUN_inline_Session()->m_serverState >= 7 && FUN_inline_Session()->m_serverState < 10) ||
						(FUN_inline_Session()->m_clientState >= 9 && FUN_inline_Session()->m_clientState < 12)) {
						FUN_inline_Session()->NetworkRacerFinished(gpRaceData->FUN_inline_Racer(i)->GetPlayerId());
					}
				}

				count++;
			}
		}

		UpdateBattleInfo();
		if (count >= gpRaceData->m_numberOfRacers - 1) {
			m_state = tBattleStateResult;
			m_time = 0.0f;
			gpInputSystem->SwitchAllForceFeedback(0);
			for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
				if (m_slots[i].m_out == 0) {
					gpRaceData->FUN_inline_Racer(i)->SetRacerControl(tRacerControlComputer);
					gTheGameManager.SetHumanInputRecorded(gpRaceData->m_pRacer[i], 0);
				}
			}

			if (gpRaceData->m_gameType != tGameTypeNetwork) {
				float y = 0.25f;
				if (m_slots[0].m_out != 0) {
					y = 0.75f;
				}
				gTheGameManager.m_pSecondaryManager->m_pMessageBox->Begin(0x210, sPoint(0.5f, y), 0.8f);
				return 1;
			}

			for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
				if (gpRaceData->FUN_inline_Racer(i)->GetPlayerKind() == 1) {
					human = i;
				}
			}

			FUN_inline_Session()->NetworkRacerFinished(gpRaceData->FUN_inline_Racer(human)->GetPlayerId());
			if (m_slots[human].m_out != 0) {
				gTheGameManager.m_pSecondaryManager->m_pMessageBox->Begin(0x211, sPoint(0.5f, 0.5f), 0.8f);
			}
			else {
				gTheGameManager.m_pSecondaryManager->m_pMessageBox->Begin(0x210, sPoint(0.5f, 0.5f), 0.8f);
			}

			if (FUN_inline_Session()->m_mode == eNetControlModeServer) {
				m_state = tBattleStateNetWaitEnd;
			}
		}

		break;
	case tBattleStateNetWaitEnd:
		if (FUN_inline_Session()->CanEndRace() != 0) {
			m_time = 0.0f;
			m_state = tBattleStateResult;
			gpInputSystem->SwitchAllForceFeedback(0);
		}

		break;
	case tBattleStateResult:
		if (p_dt >= 5.0f) {
			if (gpRaceData->m_gameType == tGameTypeNetwork) {
				if (FUN_inline_Session()->m_mode == eNetControlModeClient) {
					m_state = tBattleStateFinished;
					m_time = 0.0f;
					break;
				}

				m_state = tBattleStateWaitButton;
				m_time = 0.0f;
				break;
			}

			m_state = tBattleStateWaitButton;
			m_time = 0.0f;
		}

		break;
	case tBattleStateWaitButton:
		if (CheckHumanRacersForButtonPress(-1) != 0) {
			gTheGameManager.m_pSecondaryManager->m_pMessageBox->End();
			gTheGameManager.m_pHUDManager->ClearAllHUDs();
			gTheGameManager.m_pSecondaryManager->StartMenu(tMenuPostRace);
			m_state = tBattleStateFinished;
			for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
				gpRaceData->FUN_inline_Racer(i)->FreezePlayer(1);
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

	for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		m_slots[i].m_rank = -1;
		if (m_slots[i].m_out == 0) {
			cLegoCar* car = (cLegoCar*) gpRaceData->FUN_inline_Racer(i)->GetCurrentMobile();
			m_slots[i].m_score = car->m_health / car->m_maxHealth;
		}
	}

	rank = 1;
	while (1) {
		best = 0;
		found = 0;
		top = -1100.0f;
		for (j = 0; j < gpRaceData->m_numberOfRacers; j++) {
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
cLegoRacer* cBattleManager::GetOpponent(cLegoRacer* p_car)
{
	cLegoRacer* other = 0;

	for (int i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		if (gpRaceData->m_pRacer[i] != p_car) {
			other = gpRaceData->m_pRacer[i];
		}
	}

	return other;
}

// FUNCTION: LEGORACERS2 0x406810 FOLDED
int cBattleManager::CheckHumanRacersForButtonPress(int p_mask)
{
	for (int i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		if (gpRaceData->m_racerData[i].m_controlType == tRacerControlHuman) {
			sRawInput* input = ((cLegoRacer*) gpRaceData->m_pRacer[i])->GetControlData(1);
			if (p_mask & ((input->m_buttons[0] << 8) | input->m_buttons[1])) {
				return 1;
			}
		}
	}

	return gTheGameManager.m_pSecondaryManager->GetButtonPressed(1);
}

// FUNCTION: LEGORACERS2 0x406880
void cBattleManager::EndBattle(int p_flag)
{
	int i;

	gTheGameManager.m_pSecondaryManager->m_pMessageBox->End();
	gTheGameManager.m_pHUDManager->ClearAllHUDs();
	if (gpRaceData->m_gameType == tGameTypeNetwork) {
		gpNetworkManager->SetBroadcastingControlData(0);
	}

	for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		gpRaceData->FUN_inline_Racer(i)->SetDefaultMode();
		gpRaceData->FUN_inline_Racer(i)->FreezePlayer(1);
	}

	m_state = tBattleStateEnded;
	gTheGameManager.m_pWeaponsManager->DeActivateAllWeapons();
	if (p_flag != 0) {
		gTheGameManager.DestroyTrack();
	}

	gTheGameManager.StopMusic();
}

// FUNCTION: LEGORACERS2 0x406930
void cBattleManager::RestartBattle()
{
	EndBattle(0);
	m_state = tBattleStateStart;
	cSoundInterface::GetSoundSystem(1)->FlushCache(2);
}

// FUNCTION: LEGORACERS2 0x406960
void cBattleManager::QuitBattle()
{
	EndBattle(1);
	gTheGameManager.m_gameState = tGSDestroyWorld;
	gTheGameManager.m_waiting = 0;
}

// FUNCTION: LEGORACERS2 0x406980
int cBattleManager::GetFightPosition(cObject* p_car)
{
	for (int i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		if ((cObject*) gpRaceData->m_pRacer[i] == p_car) {
			return m_slots[i].m_rank;
		}
	}

	return 0;
}
