#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"
#include "maths.h"

#include "cheatinput.h"
#include "pausescreen.h"
#include "gamenet.h"
#include "battlemanager.h"

#include "inputstate.h"
#include "aisupervisor.h"
#include "cutscene.h"
#include "racemanager.h"
#include "reverb.h"
#include "gameflow.h"
#include "ptrlist.h"
#include "gamemanager.h"
#include "secondaryfxmanager.h"
#include "fade.h"

// The unit starts with maths.h's DOUBLE_PI initialiser (0x40b3e0 jmp -> 0x40b3f0, not annotated),
// followed by compiler-generated initialisers of derived constants (0x40b400 - 0x40b4c0, not
// reproduced).

// FUNCTION: LEGORACERS2 0x40b4e0
int cPauseDetector::UpdateObject(float p_dt)
{
	if (gpRaceData->m_gameType == tGameTypeNetwork) {
		return 0;
	}

	if (gPauseMode.m_paused != 0) {
		return 0;
	}

	if (gPauseMode.IsPauseTimeBlockOn() != 0) {
		return 0;
	}

	int pause = 0;
	int result = 0;
	switch (gTheGameManager.m_gameState) {
	case tGSRace:
		if (gTheGameManager.m_pRaceManager->m_isReplay == 0 && gTheGameManager.m_pRaceManager->m_state >= tRaceManagerStateCountdown && gTheGameManager.m_pRaceManager->m_state <= tRaceManagerStateRacing &&
			gpRaceData->m_raceType != tRaceTypeDemo) {
			pause = 1;
		}
		break;
	case tGSBattle:
		if (gTheGameManager.m_pBattleManager->m_state == tBattleStatePlaying) {
			pause = 1;
		}
		break;
	case tGSBonus:
		if (gTheGameManager.m_pBonusGameManager->m_state == tBonusStateActive) {
			pause = 1;
		}
		break;
	case tGSFoyer:
		if (gTheGameManager.m_pFoyerManager->m_state == tFoyerStateIdle && gTheGameManager.m_pSecondaryManager->m_secState != tSSMenu) {
			pause = 1;
		}
		break;
	}
	if (cEventList::m_bAnyScriptActive != 0) {
		pause = 0;
	}

	if (gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->m_mode != 0) {
		pause = 0;
	}

	if (gTheGameManager.m_pSecondaryManager->m_secState == tSSSleep && pause) {
		int found = 0;
		cLegoRacer* player = 0;
		pause = 0;
		int i;
		for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
			cLegoRacer* candidate = gpRaceData->m_pRacer[i];
			if (candidate != 0 && candidate->m_controlType == 1) {
				if ((candidate->GetEdgeControlData(0)->m_pressed & 0x200) != 0) {
					found = 1;
					player = candidate;
					break;
				}
			}
		}

		cLegoRacer* local = (cLegoRacer*) gTheGameManager.m_pSecondaryManager;
		if (gTheGameManager.m_pSecondaryManager->m_input->KeyboardPauseButtonPressed() != 0) {
			player = local;
		}
		else if (!found) {
			goto done;
		}

		gPauseMode.PauseGame((cObject*) player);
		result = 1;
	}
done:
	return result;
}

// FUNCTION: LEGORACERS2 0x40b670
void cLegoPauseController::Initialise()
{
	cPauseModeController::Initialise();
}

// FUNCTION: LEGORACERS2 0x40b680
void cLegoPauseController::ShutDown()
{
	if (m_sprite != 0) {
		m_sprite->Free();
		m_sprite = 0;
	}
	cPauseModeController::ShutDown();
}

// The secondary manager is in one of the load / save states.
static inline int IsLoadSaveState(cSecondaryManager* p_mgr)
{
	return p_mgr->m_secState == tSSLoad || p_mgr->m_secState == tSSSave;
}

// FUNCTION: LEGORACERS2 0x40b6a0
void cLegoPauseController::UpdatePauseMode(float p_dt)
{
	cPauseModeController::UpdatePauseMode(p_dt);
	if (gTheGameManager.m_pNetControl->m_mode != eNetControlModeNone) {
		gTheGameManager.m_pNetControl->UpdateObject(p_dt);
		return;
	}

	if (IsLoadSaveState(gTheGameManager.m_pSecondaryManager)) {
		gTheGameManager.m_pSecondaryManager->UpdateLoadSave(p_dt);
	}
	else {
		gTheGameManager.m_pSecondaryManager->UpdateMenu(0, p_dt);
	}
}

// FUNCTION: LEGORACERS2 0x40b6f0
void cLegoPauseController::BeginPauseMode(cObject* p_a)
{
	cPauseModeController::BeginPauseMode(p_a);
	m_unk0x14 = 0;
	m_unk0x10 = 0;
	m_unk0x0c = 0;
	m_unk0x08 = 0;
	gTheGameManager.m_pSecondaryManager->StartMenu(gTheGameManager.m_gameState == tGSFoyer ? tMenuFoyerPause : tMenuRacePause);
	if (m_sprite == 0) {
		sOverlayProps desc;
		desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] = sVec2(1.0f, 1.0f);
		desc.m_texture.m_page = -1;
		desc.m_texture.m_uv[0].Set(0.0f, 1.0f);
		desc.m_texture.m_uv[1].Set(1.0f, 0.0f);
		desc.m_color = cBGRA(0xff, 0xff, 0xff, 0x80);
		desc.m_transparency = tSubtractiveAlpha;
		m_sprite = g_overlayManager.GetOverlay(desc);
		m_sprite->SetLayer(0);
	}
	gTheGameManager.m_pReverbAreaManager->EnterPauseMode();
	gpControlInterface->m_mirrorSteering = 0;
}

// cTextureRect's constructor (overlay.h) has its out-of-line COMDAT copy here, 0x40b840.

// FUNCTION: LEGORACERS2 0x40b850
void cLegoPauseController::EndPauseMode()
{
	gTheGameManager.m_pReverbAreaManager->ExitPauseMode();
	if (m_sprite != 0) {
		m_sprite->Free();
		m_sprite = 0;
	}
	gPauseMode.SetTimeBlock(0.3f);
	unsigned int bit = (gTheGameManager.m_pSecondaryManager->m_pCheatDetector->m_active >> tLegoCheatMirrorMode) & 1;
	cRenderer::Instance()->SetMirrored(bit);
	gpControlInterface->m_mirrorSteering = bit;
	((scListPtr*) this)->Init(); // 0x5075d0 (m_unk0x04 = 0), folded with scListPtr::Init
}
