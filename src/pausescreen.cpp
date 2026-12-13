#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"
#include "maths.h"

#include "cheatinput.h"
#include "pausescreen.h"
#include "gamenet.h"
#include "battlemanager.h"

#include "inputstate.h"

#include "stubs.h"
#include "aisupervisor.h"
#include "cutscene.h"
#include "racemanager.h"
#include "reverb.h"
#include "gameflow.h"
#include "ptrlist.h"
#include "gamemanager.h"

// The unit starts with maths.h's DOUBLE_PI initialiser (0x40b3e0 jmp -> 0x40b3f0, not annotated),
// followed by compiler-generated initialisers of derived constants (0x40b400 - 0x40b4c0, not
// reproduced).

// FUNCTION: LEGORACERS2 0x40b4e0
int cPauseDetector::UpdateObject(float p_dt)
{
	if (gpRaceData->m_unk0x00 == 2) {
		return 0;
	}

	if (g_unk0x679fe0 != 0) {
		return 0;
	}

	if (gPauseMode.IsPauseTimeBlockOn() != 0) {
		return 0;
	}

	int pause = 0;
	int result = 0;
	switch (cGameManager::GetGameState()) {
	case tGSRace:
		if (g_unk0x554474->m_unk0x60 == 0 && g_unk0x554474->m_state >= 1 && g_unk0x554474->m_state <= 2 &&
			gpRaceData->m_unk0x08 != 8) {
			pause = 1;
		}
		break;
	case tGSBattle:
		if (g_unk0x554478->m_state == 3) {
			pause = 1;
		}
		break;
	case tGSBonus:
		if (g_unk0x5544b4->m_state == 2) {
			pause = 1;
		}
		break;
	case tGSFoyer:
		if (g_unk0x55447c->m_state == 1 && g_unk0x554470->m_state != 2) {
			pause = 1;
		}
		break;
	}
	if (cEventList::m_bAnyScriptActive != 0) {
		pause = 0;
	}

	if (*((sUnk0x5544a0View*) g_unk0x5544a0)->m_unk0x58 != 0) {
		pause = 0;
	}

	if (g_unk0x554470->m_state == 9 && pause) {
		int found = 0;
		cLegoRacer* player = 0;
		pause = 0;
		int i;
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			cLegoRacer* candidate = gpRaceData->m_players[i];
			if (candidate != 0 && candidate->m_unk0x6c == 1) {
				if ((candidate->GetEdgeControlData(0)->m_unk0x04 & 0x200) != 0) {
					found = 1;
					player = candidate;
					break;
				}
			}
		}

		cLegoRacer* local = (cLegoRacer*) g_unk0x554470;
		if (g_unk0x554470->m_input->KeyboardPauseButtonPressed() != 0) {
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
	return p_mgr->m_state == 3 || p_mgr->m_state == 4;
}

// FUNCTION: LEGORACERS2 0x40b6a0
void cLegoPauseController::UpdatePauseMode(float p_dt)
{
	cPauseModeController::UpdatePauseMode(p_dt);
	if (g_unk0x5544b0->m_mode != 3) {
		g_unk0x5544b0->UpdateObject(p_dt);
		return;
	}

	if (IsLoadSaveState(g_unk0x554470)) {
		g_unk0x554470->UpdateLoadSave(p_dt);
	}
	else {
		g_unk0x554470->UpdateMenu(0, p_dt);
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
	g_unk0x554470->StartMenu(cGameManager::GetGameState() == tGSFoyer ? tMenuFoyerPause : tMenuRacePause);
	if (m_sprite == 0) {
		sOverlayProps desc;
		desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] = sVec2(1.0f, 1.0f);
		desc.m_texture.m_page = -1;
		desc.m_texture.m_uv[0].Set(0.0f, 1.0f);
		desc.m_texture.m_uv[1].Set(1.0f, 0.0f);
		desc.m_color = cBGRA(0xff, 0xff, 0xff, 0x80);
		desc.m_transparency = 5;
		m_sprite = g_overlayManager.GetOverlay(desc);
		m_sprite->SetLayer(0);
	}
	g_unk0x5544bc->EnterPauseMode();
	gpControlInterface->m_unk0x68 = 0;
}

// cTextureRect's constructor (overlay.h) has its out-of-line COMDAT copy here, 0x40b840.

// FUNCTION: LEGORACERS2 0x40b850
void cLegoPauseController::EndPauseMode()
{
	g_unk0x5544bc->ExitPauseMode();
	if (m_sprite != 0) {
		m_sprite->Free();
		m_sprite = 0;
	}
	gPauseMode.FUN_004bb8f0(0.3f);
	unsigned int bit = (g_unk0x554470->m_pCheatDetector->m_active >> 0xb) & 1;
	cRenderer::Instance()->SetMirrored(bit);
	gpControlInterface->m_unk0x68 = bit;
	((scListPtr*) this)->Init(); // 0x5075d0 (m_unk0x04 = 0), folded with scListPtr::Init
}
