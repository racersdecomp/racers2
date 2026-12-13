#include "speedconv.h"
#include "gamestatics.h"
#include "hud.h"
#include "fontset.h"

#include "battlemanager.h"

#include "camera.h"
#include "checkpoint.h"
#include "foyerhotspot.h"
#include "bonusgame.h"
#include "chatbox.h"
#include "gamenet.h"
#include "cheatinput.h"
#include "hudwidget.h"
#include "gamemanager.h"
#include "gameprogress.h"
#include "gameview.h"
#include "laptimes.h"
#include "mousecursor.h"
#include "pickupmanager.h"
#include "startlights.h"
#include "maths.h"
#include "random.h"
#include "objflags.h"
#include "descinit.h"

#include <math.h>
#include <stdio.h>
#include "pickup.h"
#include "racemanager.h"
#include "hudgraphics.h"
#include "soundmanager.h"
#include "aisupervisor.h"
#include "gameflow.h"


// The lap timer of a racer as the HUD reads it (sHudStats is a view of cLapTimer, laptimes.h).
inline sHudStats* FUN_inline_Stats(cCheckPointObjectInfo* p_racer)
{
	return (sHudStats*) p_racer->m_timer;
}

// 0x42dd50 / 0x42dd60: DOUBLE_PI initialiser from maths.h. The other compiler-generated initialiser
// thunks of this unit (0x42dd70 ... 0x42df70, each a 5-byte jmp followed by the initialiser) build
// the globals below in the order they are declared.

// GLOBAL: LEGORACERS2 0x56bb78
const Vector g_unk0x56bb78(0.0f, 11.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bbd0
const Vector g_unk0x56bbd0(0.0f, 15.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bbe0
const Vector g_unk0x56bbe0(0.0f, 5.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bd18
const Vector g_unk0x56bd18(0.0f, 7.0f, -3.0f);

// GLOBAL: LEGORACERS2 0x56bbc0
const Vector g_unk0x56bbc0(0.0f, 8.0f, 0.0f);

// GLOBAL: LEGORACERS2 0x530744
const float g_unk0x530744 = 80.0f;

// GLOBAL: LEGORACERS2 0x56bc70
float g_unk0x56bc70 = 1.0f / g_unk0x530744;

// GLOBAL: LEGORACERS2 0x530758
const float g_unk0x530758 = 1.0f;

// GLOBAL: LEGORACERS2 0x56bc78
float g_unk0x56bc78 = 1.0f / g_unk0x530758;

// GLOBAL: LEGORACERS2 0x53075c
const float g_unk0x53075c = 3.83f;

// GLOBAL: LEGORACERS2 0x53076c
const float g_unk0x53076c = 0.3f;

// FUNCTION: LEGORACERS2 0x42dfa0
cHUD::cHUD(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_hudState(HUDStateInactive), m_timer(0), m_manager(*(cHUDManager**) &p_desc->m_placement),
	  m_pRacer(0), m_pCPObjectInfo(0), m_pCamera(0), pCPArrow(0), m_arrowTimer(0), m_arrowMode(0), m_arrowCPIndex(0),
	  m_rageValue(0), m_weaponTimer(0), m_weaponCountDownTimer(0), m_weaponTimerCount(0), m_pSFXPowerSpin(0), m_weaponMode(-1)
{
	int i;
	for (i = 0; i < 0x11; i++) {
		m_texts[i] = 0;
	}
	for (i = 0; i < 0x3b; i++) {
		m_sprites[i] = 0;
	}
}

// SYNTHETIC: LEGORACERS2 0x42e040
// cHUD::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x42e060
cHUD::~cHUD()
{
}


// GLOBAL: LEGORACERS2 0x53fc4c
const char* g_unk0x53fc4c = "Game Data\\HUD\\Bonus Games\\map.tga";

// The description of the HUD's 3D arrow, built from temporaries (descinit.h sInitGeneralMobile).
// The placement temporary is an sPlacementDesc (PS2 sInitAtomPhysics): its int SurfaceIndex is why the last
// field is stored from the cached zero register, not as an immediate.


// SIZE 0x38


// A position / size entry of the HUD layout table (the original loads the manager, then addresses the table: an
// inline accessor - which also gives the function the original's number of inline call sites, I2).
static inline sVec2* FUN_inline_HudPos(cHUDManager* p_manager, int p_index)
{
	return p_manager->m_positions.GetHUDPosition(p_index);
}

// FUNCTION: LEGORACERS2 0x42e070
void cHUD::InitialiseObject()
{
	cObject::InitialiseObject();
	int owner = m_manager->HUDMode;
	if (owner == 0 || owner == 2) {
		char name[0x20]; // orig: the String24 temporary sits 0x20 above this buffer
		sprintf(name, "%s CPArrow", m_name.m_name);
		// the model file name is an implicit conversion (C7: built first, lives to the end of the declaration);
		// the two names are explicit temporaries, left to right inside the nested header
		sInitGeneralMobile desc(
			sInitCObject(cObjectControl(1, 1, 1, 0, 0, 0, 0, 0, 0, 0), &String24(name), &String24(g_unk0x553888)),
			sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
			"game data\\HUD\\3D arrow\\3d arrow.md2", 0, 0, 0);
		desc.m_head.m_flags.AIData = 1; // PS2: AIData = 1, a bitfield store into the built head
		pCPArrow = new cGreenHudArrowThing(9, (sGeneralMobileDesc*) &desc);
		pCPArrow->InitialiseObject();
		cObjectControl& flags = pCPArrow->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.NoAutoDelete = 1;
	}

	sTextStringProps textDesc;
	textDesc.m_font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal];
	textDesc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
	int i;
	for (i = 0; i < 0x11; i++) {
		m_texts[i] = g_overlayManager.GetTextString(textDesc, -1);
	}

	cOverlayTextureManager* table = gTheGameManager.m_pOverlayTextureManager;
	sOverlayProps desc;
	desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 0);
	desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 1);
	desc.m_texture = *table->FUN_inline_Entry(1);
	desc.m_transparency = tAdditiveAlphaOptimised;
	desc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
	desc.m_angle = 0;
	desc.m_mode = 0;
	m_sprites[0] = g_overlayManager.GetOverlay(desc);
	m_sprites[0]->SetVisibility(0);
	m_sprites[0]->SetLayer(2);

	desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 2);
	desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 3);
	desc.m_texture = *table->FUN_inline_Entry(3);
	desc.m_transparency = tAdditiveAlphaOptimised;
	desc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
	desc.m_angle = 0;
	desc.m_mode = 0;
	m_sprites[1] = g_overlayManager.GetOverlay(desc);
	m_sprites[1]->SetVisibility(0);
	m_sprites[1]->SetLayer(2);

	desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 4);
	desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 5);
	desc.m_texture = *table->FUN_inline_Entry(5);
	desc.m_transparency = tAdditiveAlphaOptimised;
	desc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
	desc.m_angle = 0;
	desc.m_mode = 0;
	m_sprites[2] = g_overlayManager.GetOverlay(desc);
	m_sprites[2]->SetVisibility(0);
	m_sprites[2]->SetLayer(2);

	// Six speedometer digits.
	sVec2 size = *FUN_inline_HudPos(m_manager, 7);
	size.m_x *= 0.2f;
	desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 6);
	sVec2& max = desc.m_rect[1]; // UNSURE-REF: reference local reproduces original order; author intent unverified
	max.m_x += size.m_x;
	max.m_y += size.m_y;
	desc.m_texture = *table->FUN_inline_Entry(21);
	desc.m_transparency = tAdditiveAlphaOptimised;
	desc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
	desc.m_angle = 0;
	desc.m_mode = 0;
	for (i = 0; i < 6; i++) {
		m_sprites[3 + i] = g_overlayManager.GetOverlay(desc);
		m_sprites[3 + i]->SetVisibility(0);
		m_sprites[3 + i]->SetLayer(2);
		desc.m_rect[0].m_x += size.m_x;
		desc.m_rect[1].m_x += size.m_x;
	}
	m_currentSpeed = 0.0f;
	m_schmittTimer = 1.0f;

	// Three digits (m_sprites[10 - 12]).
	// A second size variable (not `size` reused): its later symbol id gives the original's operand order in the
	// x sums below (orig loads size.x first here, rect.x first in the six-digit loop; X16).
	sVec2 size3 = *FUN_inline_HudPos(m_manager, 0x13);
	size3.m_x *= (1.0f / 3.0f);
	desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 0x12);
	desc.m_rect[1].m_x += size3.m_x;
	desc.m_rect[1].m_y += size3.m_y;
	desc.m_texture = *table->FUN_inline_Entry(30);
	for (i = 0; i < 3; i++) {
		m_sprites[10 + i] = g_overlayManager.GetOverlay(desc);
		m_sprites[10 + i]->SetVisibility(0);
		m_sprites[10 + i]->SetLayer(1);
		desc.m_rect[0].m_x += size3.m_x;
		desc.m_rect[1].m_x += size3.m_x;
	}

	if (gpRaceData->m_adventureMode) {
		desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 8);
		desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 9);
		desc.m_texture = *table->FUN_inline_Entry(6);
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
		desc.m_angle = 0;
		desc.m_mode = 0;
		m_sprites[9] = g_overlayManager.GetOverlay(desc);
		m_sprites[9]->SetVisibility(0);
		m_sprites[9]->SetLayer(2);
	}

	if (m_manager->HUDMode == HUDModeRace) {
		int position = gpRaceData->m_raceType != tRaceTypeBattle ? 0x14 : 0x3b;
		desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, position);
		desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 0x15);
		desc.m_texture = *table->FUN_inline_Entry(31);
		m_sprites[13] = g_overlayManager.GetOverlay(desc);
		m_sprites[13]->SetVisibility(0);
		m_sprites[13]->SetLayer(1);

		desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 0xc);
		desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 0xd);
		desc.m_texture = *table->FUN_inline_Entry(7);
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
		desc.m_angle = 0;
		desc.m_mode = 1;
		m_sprites[14] = g_overlayManager.GetOverlay(desc);
		m_sprites[14]->SetVisibility(0);
		m_sprites[14]->SetLayer(2);
		m_sprites[15] = g_overlayManager.GetOverlay(desc);
		m_sprites[15]->SetVisibility(0);
		m_sprites[15]->SetLayer(2);

		desc.m_rect[1] = desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 0x11);
		desc.m_texture = *table->FUN_inline_Entry(27);
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_mode = 1;
		m_sprites[16] = g_overlayManager.GetOverlay(desc);
		m_sprites[16]->SetVisibility(0);
		m_sprites[16]->SetLayer(2);

		if (gpRaceData->m_raceType != tRaceTypeBattle) {
			desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 0xe);
			desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 0xf);
		}
		else {
			desc.m_rect[1] = desc.m_rect[0] = *FUN_inline_HudPos(m_manager, 0x41);
			desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 0x42);
		}
		desc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
		desc.m_texture = *table->FUN_inline_Entry(28);
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_angle = 0;
		desc.m_mode = 1;
		m_sprites[17] = g_overlayManager.GetOverlay(desc);
		m_sprites[17]->SetVisibility(0);
		m_sprites[17]->SetLayer(2);

		desc.m_rect[1] = desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] += *FUN_inline_HudPos(m_manager, 0x10);
		desc.m_texture = *table->FUN_inline_Entry(29);
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_color = cBGRA(0xff, 0xff, 0xff, 0);
		desc.m_angle = 0;
		desc.m_mode = 1;
		for (i = 0; i < 8; i++) {
			m_sprites[18 + i] = g_overlayManager.GetOverlay(desc);
			m_sprites[18 + i]->SetVisibility(0);
			m_sprites[18 + i]->SetLayer(3);
		}
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_mode = 1;
		for (i = 0; i < 8; i++) {
			m_sprites[26 + i] = g_overlayManager.GetOverlay(desc);
			m_sprites[26 + i]->SetVisibility(0);
			m_sprites[26 + i]->SetLayer(2);
		}
	}

	if (m_manager->HUDMode == HUDModeBonusGame) {
		sOverlayProps map;
		sBonusGameHUDItems bonus;
		map.m_rect[1] = map.m_rect[0] = *FUN_inline_HudPos(m_manager, 0x41);
		map.m_rect[1] += *FUN_inline_HudPos(m_manager, 0x42);
		map.m_mode = 0;
		map.m_texture.m_uv[0].m_x = 0.0f;
		map.m_texture.m_uv[0].m_y = 1.0f;
		map.m_texture.m_uv[1].m_x = 1.0f;
		map.m_texture.m_uv[1].m_y = 0.0f;
		int texture = gpRenderer->LoadTexture(g_unk0x53fc4c, 0, -1, 1, 1);
		map.m_texture.m_page = texture;
		map.m_transparency = tAdditiveAlphaOptimised;
		map.m_color = cBGRA(0xff, 0xff, 0xff, 0);
		bonus.m_pMapOverlay = m_sprites[34] = g_overlayManager.GetOverlay(map);
		m_sprites[34]->SetVisibility(0);
		map.m_transparency = tNotTransparent;
		map.m_color = 0xffffffff;
		for (i = 0; i < 0x18; i++) {
			m_sprites[35 + i] = g_overlayManager.GetOverlay(map);
			m_sprites[35 + i]->SetLayer(2);
			m_sprites[35 + i]->SetVisibility(0);
		}
		m_sprites[57]->SetLayer(3);
		bonus.m_ppCarriedOverlays = &m_sprites[36];
		bonus.m_ppPickupOverlays = &m_sprites[41];
		bonus.m_pPlayerOverlay = m_sprites[57];
		bonus.m_pTargetOverlay = m_sprites[58];
		bonus.m_pScoreOverlay = m_sprites[35];
		bonus.m_pScoreString = m_texts[6];
		bonus.m_mapTexture = texture;
		gTheGameManager.m_pBonusGameManager->SetUpHUD(bonus);
	}

	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	String24 sample("Power spin");

	// static local at 0x56bc98 (not a reccmp GLOBAL: D8)
	// ?s_file@?1??InitialiseObject@cHUD@@QAEXXZ@4VsFileName@@A
	static sFileName s_file("Game Data\\sounds\\front end\\Powrspin.vag");

	// static local at 0x56bd38 (not a reccmp GLOBAL: D8)
	// ?s_desc@?1??InitialiseObject@cHUD@@QAEXXZ@4VsSoundDesc@@A
	// Built with m_unk0xd8 = 0, like the start-light sounds (0x40f7e0).
	static sInitSoundEffect s_desc(sample, s_file, m_name, 0);

	sound->SfxAddSound(&s_desc, this, 0);
	m_pSFXPowerSpin = sound->SfxGetSound(this, &sample);
}

// 0x42f3a0: scalar deleting destructor of cUnk0x5308d0 (the inline destructor is part of it).

// FUNCTION: LEGORACERS2 0x42f3f0
void cHUD::ShutDownObject()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	if (m_pSFXPowerSpin) {
		sound->SfxRemoveSound(m_pSFXPowerSpin);
		m_pSFXPowerSpin = 0;
	}
	cOverlay** sprite = &m_sprites[0x3a];
	int i = 0x3b;
	do {
		if (*sprite) {
			(*sprite)->Free();
			*sprite = 0;
		}
		sprite--;
		i--;
	} while (i != 0);
	cTextString** text = &m_texts[0x10];
	i = 0x11;
	do {
		(*text)->Free();
		*text = 0;
		text--;
		i--;
	} while (i != 0);
	if (pCPArrow) {
		pCPArrow->ShutDownObject();
		if (pCPArrow) {
			delete pCPArrow;
		}
	}
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x42f490
void cHUD::StartHUD(cLegoRacer* p_car)
{
	cCheckPointSupervisor* table;
	float height;
	if (m_manager->HUDMode == HUDModeRace && cGameManager::GetGameState() == tGSRace) {
		table = gTheGameManager.m_pRaceManager->m_unk0x64;
		if (!table) {
			return;
		}
		cGeneralMobile* racer = p_car->GetCurrentMobile();
		m_pCPObjectInfo = (sHudRacer*) table->FUN_inline_Find(racer);
	}
	m_pRacer = p_car;
	m_pCamera = p_car->m_unk0xa8;
	SetOverlayCameraType(m_pCamera->m_viewOverlaysType);
	if (pCPArrow) {
		FUN_inline_SetArrowCamera(pCPArrow, 0, m_pCamera);
	}
	m_currentSpeed = 0.0f;
	m_schmittTimer = 1.0f;
	m_screenProjectionScaleX = 0.5f / tanf(m_pCamera->m_horizFOV * 0.5f);
	m_screenProjectionScaleY = 0.5f / tanf(m_pCamera->m_vertFOV * 0.5f);
	m_hudState = HUDStateOff;
	m_timer = 0;
	height = m_pRacer->m_unk0x190;
	m_rageValue = height;
	m_arrowTimer = 0;
	m_arrowMode = 0;
	if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
		sHudRecord* record = (sHudRecord*) gpGameData->FUN_inline_Records()->GetBestLapTime(gpRaceData->m_worldID, gpRaceData->m_trackID);
		m_recordTime = record->m_unk0x14;
		m_newRecordTimer = -1.0f;
	}
	m_weaponMode = -1;
	m_flags.FUN_inline_ClearFlag(4);
}

// FUNCTION: LEGORACERS2 0x42f600
void cHUD::EndHUD()
{
	ClearHUD();
	m_hudState = HUDStateInactive;
}

// FUNCTION: LEGORACERS2 0x42f620
void cHUD::SetUpHUD()
{
	int i;
	float scale;
	switch (m_hudState) {
	case HUDStateFinished: {
		if (m_manager->HUDMode != HUDModeRace || cGameManager::GetGameState() != tGSRace || gTheGameManager.m_pRaceManager->m_unk0x60 != 0) {
			return;
		}
		cFont* font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal];
		int place = m_pCPObjectInfo->GetRacePosition();
		int placeText = place + 0x2b;
		int message;
		if (place > 3 || place == gpRaceData->m_numPlayers) {
			message = 0x24;
		}
		else if (place == 1) {
			message = 0x21;
		}
		else if (place == 2) {
			message = 0x22;
		}
		else if (place == 3) {
			message = 0x23;
		}
		else {
			message = -1;
		}
		if (message != -1) {
			m_texts[0]->SetFont(*font);
			m_texts[0]->SetText(message, 1, 0);
			m_texts[0]->SetScale(FUN_inline_HudPos(m_manager, 0x32)->m_x);
			m_texts[0]->SetPosition(*FUN_inline_HudPos(m_manager, 0x31), -1);
			m_texts[0]->SetLayer(4);
		}
		if (placeText != -1) {
			m_texts[1]->SetFont(*font);
			m_texts[1]->SetText(placeText, 1, 0);
			m_texts[1]->SetPosition(*FUN_inline_HudPos(m_manager, 0x33), -1);
			m_texts[1]->SetLayer(4);
		}
		if (gpRaceData->m_gameType != tGameTypeNetwork) {
			m_texts[3]->SetFont(*font);
			m_texts[3]->SetText(0x25, 1, 0);
			m_texts[3]->SetPosition(*FUN_inline_HudPos(m_manager, 0x34), -1);
			m_texts[3]->SetLayer(4);
			m_texts[4]->SetFont(*font);
			m_texts[4]->SetText(0x26, 1, 0);
			m_texts[4]->SetPosition(*FUN_inline_HudPos(m_manager, 0x36), -1);
			m_texts[4]->SetLayer(4);
			scale = 0.8f;
			if (gpRaceData->m_gameType != tGameTypeSplitScreen) {
				scale = 1.0f;
			}
			sHudStats* stats = FUN_inline_Stats(m_pCPObjectInfo);
			cTimerText time(stats->m_unk0x60 + stats->m_unk0x5c, 0x3a);
			m_texts[5]->SetFont(*font);
			m_texts[5]->SetScale(scale);
			m_texts[5]->SetText((unsigned char*) time.m_text, 0xd, 0);
			m_texts[5]->SetPosition(*FUN_inline_HudPos(m_manager, 0x35), -1);
			m_texts[5]->SetLayer(4);
			float* lapTimes = stats->m_unk0x7c;
			int laps = stats->m_unk0x78;
			if (laps > 9) {
				laps = 9;
			}
			sVec2 pos = *FUN_inline_HudPos(m_manager, 0x37);
			float step = 0.055f;
			if (gpRaceData->m_gameType != tGameTypeSplitScreen) {
				step = 0.04f;
			}
			for (i = 0; i < laps; i++) {
				float lap = lapTimes[i];
				cTextString* text = m_texts[6 + i];
				time.ConvertTimeToText(lap);
				text->SetFont(*font);
				text->SetScale(scale);
				text->SetText((unsigned char*) time.m_text, 0xd, 0);
				text->SetPosition(pos, -1);
				text->SetLayer(4);
				pos.m_y += step;
			}
		}
		else {
			UpdateNetworkRaceResultsText();
		}
		break;
	}
	case HUDStateFadeUp: {
			cFont* font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal];
			m_texts[0]->SetFont(*font);
			m_texts[0]->SetLayer(4);
			m_texts[0]->SetText(0x20, 0, 0);
			m_texts[0]->SetPosition(*FUN_inline_HudPos(m_manager, 0x27), -1);
			m_texts[0]->SetScale(FUN_inline_HudPos(m_manager, 0x28)->m_x);
			UpdateSpeedo();
			scale = FUN_inline_HudPos(m_manager, 0x2c)->m_x;
			m_texts[1]->SetScale(scale);
			m_texts[2]->SetScale(scale);
			m_texts[3]->SetScale(scale);
			SetUpCarUpgrades();
			if (m_manager->HUDMode != HUDModeBonusGame && gpRaceData->m_raceType != tRaceTypeTimeAttack) {
				for (i = 0; i < 5; i++) {
					m_sprites[3 + i]->SetVisibility(1);
				}
				UpdateRageGauge(0);
			}
			if (gpRaceData->m_adventureMode) {
				m_sprites[9]->SetVisibility(1);
				m_texts[16]->SetFont(*font);
				m_texts[16]->SetLayer(4);
				sVec2 pos = *FUN_inline_HudPos(m_manager, 8);
				pos += *FUN_inline_HudPos(m_manager, 0x2d);
				m_texts[16]->SetPosition(pos, -1);
				m_texts[16]->SetScale(FUN_inline_HudPos(m_manager, 0x2e)->m_x);
				UpdateGoldenBrick();
			}
			if (m_manager->HUDMode == HUDModeRace && cGameManager::GetGameState() == tGSRace) {
				m_texts[4]->SetFont(*font);
				m_texts[5]->SetFont(*font);
				m_texts[6]->SetFont(*font);
				m_texts[7]->SetFont(*font);
				m_texts[8]->SetFont(*font);
				m_texts[9]->SetFont(*font);
				m_texts[4]->SetLayer(4);
				m_texts[5]->SetLayer(4);
				m_texts[6]->SetLayer(4);
				m_texts[7]->SetLayer(4);
				m_texts[8]->SetLayer(4);
				m_texts[9]->SetLayer(4);
				m_texts[4]->SetText(0x1d, 0, 0);
				m_texts[6]->SetText(0x1e, 0, 0);
				m_texts[8]->SetText(0x1f, 0, 0);
				m_texts[4]->SetPosition(*FUN_inline_HudPos(m_manager, 0x18), -1);
				m_texts[5]->SetPosition(*FUN_inline_HudPos(m_manager, 0x19), -1);
				m_texts[6]->SetPosition(*FUN_inline_HudPos(m_manager, 0x1a), -1);
				m_texts[7]->SetPosition(*FUN_inline_HudPos(m_manager, 0x1b), -1);
				m_texts[8]->SetPosition(*FUN_inline_HudPos(m_manager, 0x1c), -1);
				m_texts[9]->SetPosition(*FUN_inline_HudPos(m_manager, 0x1d), -1);
				scale = FUN_inline_HudPos(m_manager, 0x1e)->m_x;
				m_texts[4]->SetScale(scale);
				m_texts[5]->SetScale(scale);
				m_texts[6]->SetScale(scale);
				m_texts[7]->SetScale(scale);
				m_texts[8]->SetScale(scale);
				m_texts[9]->SetScale(scale);
				UpdateRaceTimes();
				SetRecordText();
				float placeScale = FUN_inline_HudPos(m_manager, 0x20)->m_x;
				cTextString* last = m_texts[6];
				float gap = placeScale * (font->m_spaceWidth * font->m_xScale); // plain: the accessor adds an inline site the original lacks (99.08)
				sVec2 pos = last->m_desc.m_pos;
				float lastWidth = last->m_width;
				pos.m_x = (gap + gap) + (lastWidth + pos.m_x);
				m_texts[10]->SetFont(*font);
				m_texts[10]->SetLayer(4);
				m_texts[10]->SetPosition(pos, -1);
				m_texts[10]->SetScale(placeScale);
				UpdateLap();
				m_texts[11]->SetFont(*font);
				m_texts[11]->SetLayer(4);
				m_texts[11]->SetPosition(*FUN_inline_HudPos(m_manager, 0x21), -1);
				m_texts[11]->SetScale(FUN_inline_HudPos(m_manager, 0x22)->m_x);
				UpdateRacePosition();
				m_sprites[17]->SetPosition(*FUN_inline_HudPos(m_manager, 0xe));
				m_sprites[17]->SetSize(m_manager->m_size);
				m_sprites[17]->SetVisibility(1);
				UpdateMap();
				for (i = 0; i < gpRaceData->m_numPlayers; i++) {
					m_sprites[18 + i]->SetAlpha(0);
				}
				if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
					return;
				}
				m_sprites[14]->SetVisibility(1);
				m_sprites[14]->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(7));
				m_sprites[14]->SetAlpha(0xff);
				m_sprites[15]->SetVisibility(1);
				m_sprites[15]->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(7));
				m_sprites[15]->SetAlpha(0);
				return;
			}
			if (cGameManager::GetGameState() == tGSBattle) {
				m_sprites[17]->SetPosition(*FUN_inline_HudPos(m_manager, 0x3a));
				m_sprites[17]->SetSize(m_manager->m_size);
				m_sprites[17]->SetVisibility(1);
				UpdateMap();
				for (i = 0; i < gpRaceData->m_numPlayers; i++) {
					m_sprites[18 + i]->SetVisibility(1);
					m_sprites[18 + i]->SetAlpha(0);
				}
				m_sprites[14]->SetVisibility(1);
				m_sprites[14]->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(7));
				m_sprites[14]->SetAlpha(0xff);
				m_sprites[15]->SetVisibility(1);
				m_sprites[15]->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(7));
				m_sprites[15]->SetAlpha(0);
				m_texts[11]->SetFont(*font);
				m_texts[11]->SetLayer(4);
				m_texts[11]->SetPosition(*FUN_inline_HudPos(m_manager, 0x3c), -1);
				m_texts[11]->SetScale(FUN_inline_HudPos(m_manager, 0x22)->m_x);
				UpdateRacePosition();
				return;
			}
			if (cGameManager::GetGameState() == tGSBonus) {
				m_texts[4]->SetFont(*font);
				m_texts[5]->SetFont(*font);
				m_texts[4]->SetLayer(4);
				m_texts[5]->SetLayer(4);
				m_texts[4]->SetText(0x89, 0, 0);
				m_texts[4]->SetPosition(*FUN_inline_HudPos(m_manager, 0x3f), -1);
				m_texts[5]->SetPosition(*FUN_inline_HudPos(m_manager, 0x3d), -1);
				m_texts[4]->SetScale(FUN_inline_HudPos(m_manager, 0x40)->m_x);
				m_texts[5]->SetScale(FUN_inline_HudPos(m_manager, 0x3e)->m_x);
				UpdateBonusTimer();
			}
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x430090
void cHUD::SetUpCarUpgrades()
{
	if (gpRaceData->m_adventureMode) {
		cCarUpgradeAwards count = gTheGameManager.m_pStoryManager->m_medals;
		cFont* font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal];
		m_texts[1]->SetFont(*font);
		m_texts[2]->SetFont(*font);
		m_texts[3]->SetFont(*font);
		m_texts[1]->SetLayer(4);
		m_texts[2]->SetLayer(4);
		m_texts[3]->SetLayer(4);
		int i;
		for (i = 0; i < 3; i++) {
			int index;
			int key;
			switch (i) {
			case 1:
				index = 2;
				key = 1;
				break;
			case 2:
				index = 3;
				key = 2;
				break;
			default:
				index = 1;
				key = 0;
				break;
			}
			char buffer[16];
			sprintf(buffer, "%d", count.GetNumCarBonuses(key));
			m_texts[index]->SetText((unsigned char*) buffer, 4, 0);
		}
		cHUDManager* m1 = m_manager;
		sVec2 pos = *m1->m_positions.GetHUDPosition(0);
		cHUDManager* m2 = m_manager;
		pos += *m2->m_positions.GetHUDPosition(0x29);
		m_texts[1]->SetPosition(pos, -1);
		cHUDManager* m3 = m_manager;
		pos = *m3->m_positions.GetHUDPosition(2);
		cHUDManager* m4 = m_manager;
		pos += *m4->m_positions.GetHUDPosition(0x2a);
		m_texts[2]->SetPosition(pos, -1);
		cHUDManager* m5 = m_manager;
		pos = *m5->m_positions.GetHUDPosition(4);
		cHUDManager* m6 = m_manager;
		pos += *m6->m_positions.GetHUDPosition(0x2b);
		m_texts[3]->SetPosition(pos, -1);
		for (int j = 0; j < 3; j++) {
			int sprite;
			int rect;
			int key;
			switch (j) {
			case 1:
				sprite = 1;
				rect = 2;
				key = 1;
				break;
			case 2:
				sprite = 2;
				rect = 4;
				key = 2;
				break;
			default:
				rect = 0;
				sprite = 0;
				key = 0;
				break;
			}
			if (count.HasCarUpgrade(key) == 0) {
				rect++;
			}
			m_sprites[sprite]->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(rect));
			m_sprites[sprite]->SetVisibility(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4302c0
void cHUD::SetOverlayCameraType(int p_value)
{
	int i;
	for (i = 0; i < 0x3b; i++) {
		if (m_sprites[i]) {
			m_sprites[i]->m_desc.m_viewport = (eOverlayCamera) p_value;
		}
	}
	for (i = 0; i < 0x11; i++) {
		if (m_texts[i]) {
			m_texts[i]->m_desc.m_viewport = (eOverlayCamera) p_value;
		}
	}
}


// FUNCTION: LEGORACERS2 0x430300
int cHUD::UpdateObject(float p_time)
{
	int result = 0;
	int i;
	switch (m_hudState) {
	case HUDStateOff: {
		cRaceManager* race = gTheGameManager.m_pRaceManager;
		int show = 0;
		if (cGameManager::GetGameState() != tGSRace) {
			show = 1;
		}
		else if (race->m_state == 1) {
			if (race->m_unk0x6c->m_state > 2) {
				show = 1;
			}
		}
		else if (race->m_state == 2) {
			show = 1;
		}
		if (show) {
			m_timer = 0;
			if (race != 0 && race->m_unk0x60 != 0) {
				m_hudState = HUDStateReplay;
			}
			else {
				m_hudState = HUDStateFadeUp;
			}
			SetUpHUD();
		}
		break;
	}
	case HUDStateFadeUp:
		m_timer = p_time + m_timer;
		p_time = m_timer * g_unk0x56bc78;
		if (p_time >= 1.0f) {
			cGreenHudArrowThing* arrow = pCPArrow;
			p_time = 1.0f;
			m_timer = 0;
			m_hudState = HUDStateStartRace;
			if (arrow) {
				FUN_inline_SetHidden(arrow, 1);
			}
		}
		for (i = 0; i < 0x11; i++) {
			if (m_texts[i]) {
				m_texts[i]->SetAlpha(FloatToInt(p_time * 255.0f));
			}
		}
		for (i = 0; i < 0x3b; i++) {
			if (m_sprites[i]) {
				if (i != 0x22) {
					m_sprites[i]->SetAlpha(FloatToInt(p_time * 255.0f));
				}
				else {
					m_sprites[i]->SetAlpha(FloatToInt(p_time * 128.0f));
				}
			}
		}
		break;
	case HUDStateStartRace:
		m_timer = p_time + m_timer;
		if (m_manager->HUDMode == HUDModeRace && cGameManager::GetGameState() == tGSRace) {
			int state = gTheGameManager.m_pRaceManager->m_unk0x6c->m_state;
			if (state > 2 && state < 5) {
				UpdateCPArrow(p_time);
			}
			else if (state == 5) {
				m_hudState = HUDStateNormal;
				m_timer = 0;
			}
		}
		else {
			m_hudState = HUDStateNormal;
			m_timer = 0;
		}
		result = 1;
		break;
	case HUDStateNormal:
		m_timer = p_time + m_timer;
		if (m_manager->HUDMode == HUDModeRace && cGameManager::GetGameState() == tGSRace) {
			int place = UpdateLap();
			if (place <= gpRaceData->m_numberOfLaps) {
				UpdateRaceTimes();
				UpdateRacePosition();
				UpdateSpeedo();
				UpdateCPArrow(p_time);
				UpdateMap();
				UpdateRageGauge(p_time);
				UpdateGoldenBrick();
				UpdateWeaponIcon(p_time);
				UpdateStealWeaponIcons();
				UpdateTarget();
				UpdateRecordLapDisplay(p_time);
			}
			else {
				ClearHUD();
				m_hudState = HUDStateFinished;
				m_timer = 0;
				SetUpHUD();
			}
		}
		else if (cGameManager::GetGameState() == tGSBattle) {
			if (gTheGameManager.m_pBattleManager->m_state < 4) {
				if (gpRaceData->m_numPlayers == 2) {
					UpdateCPArrow(p_time);
				}
				UpdateMap();
				UpdateSpeedo();
				UpdateRageGauge(p_time);
				UpdateWeaponIcon(p_time);
				UpdateRacePosition();
			}
			else {
				ClearHUD();
				m_hudState = HUDStateFinished;
			}
		}
		else if (cGameManager::GetGameState() == tGSBonus) {
			UpdateSpeedo();
			UpdateBonusTimer();
			UpdateGoldenBrick();
			gTheGameManager.m_pBonusGameManager->FUN_00498100();
		}
		else {
			UpdateSpeedo();
			UpdateRageGauge(p_time);
			UpdateGoldenBrick();
			UpdateCPArrow(p_time);
		}
		result = 1;
		break;
	case HUDStateReplay:
		if (m_manager->HUDMode != HUDModeRace) {
			break;
		}
		if (m_pCPObjectInfo->GetLap() <= gpRaceData->m_numberOfLaps) {
			break;
		}
		ClearHUD();
		m_hudState = HUDStateFinished;
		m_timer = 0;
		SetUpHUD();
		for (i = 0; i < 0x11; i++) {
			if (m_texts[i]) {
				m_texts[i]->SetAlpha(0xff);
			}
		}
		result = 1;
		break;
	case HUDStateFinished:
		m_timer = p_time + m_timer;
		if (m_manager->HUDMode == HUDModeRace) {
			int done;
			if (gpRaceData->m_gameType == tGameTypeNetwork && cGameManager::GetGameState() == tGSRace) {
				UpdateNetworkRaceResultsText();
			}
			if (cGameManager::GetGameState() == tGSRace) {
				cRaceManager* race = gTheGameManager.m_pRaceManager;
				done = race->m_state == 6;
				if (race->m_unk0x60 != 0) {
					done = 0;
				}
			}
			else {
				done = gTheGameManager.m_pBattleManager->m_state == 6;
			}
			if (done) {
				m_texts[2]->SetFont(*gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal]);
				m_texts[2]->SetText(0x2b, 1, 0);
				cHUDManager* mgr = m_manager;
				m_texts[2]->SetScale(mgr->m_positions.GetHUDPosition(0x39)->m_x);
				cHUDManager* mgr2 = m_manager;
				m_texts[2]->SetPosition(*mgr2->m_positions.GetHUDPosition(0x38), -1);
				m_texts[2]->SetLayer(4);
				m_hudState = HUDStateWaitForPress;
				m_timer = 0;
			}
		}
		result = 1;
		break;
	default:
		break;
	}
	return result;
}

// Seconds on a lap clock (the fraction added to the whole seconds).
inline float FUN_inline_ClockSeconds(const sLapClock* p_clock)
{
	return p_clock->m_frac + p_clock->m_sec;
}

// FUNCTION: LEGORACERS2 0x4307a0
void cHUD::UpdateNetworkRaceResultsText()
{
	int count = gpRaceData->m_numPlayers;
	sVec2 namePos = *FUN_inline_HudPos(m_manager, 0x35);
	sVec2 timePos = *FUN_inline_HudPos(m_manager, 0x37);
	cCheckPointSupervisor* table = gTheGameManager.m_pRaceManager->m_unk0x64;
	cFont* font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal];
	// The matching racer and player persist across places (the original leaves them stale when nobody
	// finished in a given place, and never initialises them - as here).
	sHudRacer* finisher;
	unsigned short* name;
	for (int i = 0; i < count; i++) {
		for (int n = 0; n < count; n++) {
			cLegoRacer* car = gpRaceData->m_players[n];
			cGeneralMobile* mob = (cGeneralMobile*) car->GetCurrentMobile();
			sHudRacer* racer = table->FUN_inline_Find(mob);
			if (racer->GetRacePosition() == i + 1) {
				finisher = racer;
				name = gTheGameManager.m_pNetControl->FUN_inline_GetPlayerName(gTheGameManager.m_pNetControl->FUN_inline_FindPlayer(car->m_unk0x5c))->m_name;
			}
		}
		m_texts[3 + i]->SetFont(*font);
		m_texts[3 + i]->SetText((wchar_t*) name, 1, 0);
		m_texts[3 + i]->SetPosition(namePos, -1);
		m_texts[3 + i]->SetLayer(4);
		namePos.m_y += 0.05f;
		cTimerText time(FUN_inline_ClockSeconds(&finisher->m_timer->m_total), 0x3a);
		m_texts[11 + i]->SetFont(*font);
		m_texts[11 + i]->SetText((unsigned char*) time.m_text, 5, 0);
		m_texts[11 + i]->SetPosition(timePos, -1);
		m_texts[11 + i]->SetLayer(4);
		timePos.m_y += 0.05f;
	}
}

// GLOBAL: LEGORACERS2 0x56bd24
char g_unk0x56bd24[0x10];

// FUNCTION: LEGORACERS2 0x4309c0
int cHUD::UpdateLap()
{
	int place = m_pCPObjectInfo->GetLap();
	char* out = g_unk0x56bd24;
	int count = 2;
	if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
		count = 1;
	}
	for (int part = 0; part < count; part++) {
		if (part != 0) {
			*out++ = '/';
		}
		int value;
		if (part == 0) {
			value = place;
		}
		else {
			value = gpRaceData->m_numberOfLaps;
		}
		int digits[3];
		digits[0] = 0;
		digits[1] = 0;
		digits[2] = 0;
		for (int n = 0; n < 3; n++) {
			digits[n] = value % 10;
			value /= 10;
			if (value == 0) {
				break;
			}
		}
		int started = 0;
		for (int j = 2; j >= 0; j--) {
			if (digits[j] != 0 || started != 0 || j == 0) {
				started = 1;
				*out++ = (char) digits[j] + '0';
			}
		}
	}
	*out = 0;
	m_texts[10]->SetText((unsigned char*) g_unk0x56bd24, 0xc, 0);
	return place;
}

// FUNCTION: LEGORACERS2 0x430ad0
void cHUD::UpdateRaceTimes()
{
	sHudStats* stats = FUN_inline_Stats(m_pCPObjectInfo);
	cTimerText time(0.0f, 0x3a);
	m_manager->m_positions.GetHUDPosition(0x1e);
	for (int i = 0; i < 3; i++) {
		float value;
		int index;
		switch (i) {
		case 1:
			value = stats->m_unk0x68 + stats->m_unk0x64;
			index = 7;
			break;
		case 2:
			if (stats->m_unk0x84 == 0) {
				value = 0.0f;
			}
			else {
				value = *stats->m_unk0x88;
			}
			index = 9;
			break;
		default:
			value = stats->m_unk0x60 + stats->m_unk0x5c;
			index = 5;
			break;
		}
		time.ConvertTimeToText(value);
		m_texts[index]->SetText((unsigned char*) time.m_text, 0xc, 0);
	}
}

// FUNCTION: LEGORACERS2 0x430b80
void cHUD::UpdateBonusTimer()
{
	cTimerText time(0.0f, 0x3a);
	time.ConvertTimeToText(FUN_inline_Float(gTheGameManager.m_pBonusGameManager->m_gameTimer));
	m_texts[5]->SetText((unsigned char*) time.m_text, 4, 0);
	cHUDManager* mgr = m_manager;
	m_texts[5]->SetScale(FUN_inline_Float(mgr->m_positions.GetHUDPosition(0x3e)->m_x));
}

// FUNCTION: LEGORACERS2 0x430bf0
void cHUD::UpdateRecordLapDisplay(float p_time)
{
	if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
		if (m_newRecordTimer < 0.0f) {
			sHudRacer* racer = m_pRacer->m_unk0x120;
			unsigned int flags = racer->GetStateFlags();
			if ((flags & 4) && (flags & 8)) {
				float best = FUN_inline_Stats(racer)->m_unk0x6c;
				if (m_recordTime < 0.0f || best < m_recordTime) {
					m_recordTime = best;
					m_newRecordTimer = g_unk0x53075c;
					cTextString* text = m_texts[14];
					text->SetFont(*gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal]);
					text->SetLayer(4);
					cHUDManager* m1 = m_manager;
					text->SetScale(m1->m_positions.GetHUDPosition(0x26)->m_x);
					text->SetText(0x140, 0x49, 0);
					cHUDManager* m2 = m_manager;
					text->SetPosition(*m2->m_positions.GetHUDPosition(0x25), -1);
				}
			}
		}
		else {
			p_time = m_newRecordTimer - p_time;
			m_newRecordTimer = p_time;
			if (p_time < 0.0f) {
				m_texts[14]->SetText(-1, 0, 0);
				SetRecordText();
				return;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x430d20
void cHUD::SetRecordText()
{
	if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
		cFont* font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal];
		m_texts[12]->SetFont(*font);
		m_texts[13]->SetFont(*font);
		m_texts[12]->SetLayer(4);
		m_texts[13]->SetLayer(4);
		cHUDManager* m1 = m_manager;
		sVec2 start = *m1->m_positions.GetHUDPosition(0x23);
		cHUDManager* m2 = m_manager;
		sVec2 end = *m2->m_positions.GetHUDPosition(0x24);
		m_texts[12]->SetPosition(start, -1);
		m_texts[13]->SetPosition(end, -1);
		cHUDManager* m3 = m_manager;
		float scale = m3->m_positions.GetHUDPosition(0x1e)->m_x;
		m_texts[12]->SetScale(scale);
		m_texts[13]->SetScale(scale);
		sHudRecord record = *(sHudRecord*) gpGameData->FUN_inline_Records()->GetBestLapTime(gpRaceData->m_worldID, gpRaceData->m_trackID);
		cTimerText time(record.m_unk0x14, 0x3a);
		m_texts[13]->SetText((unsigned char*) time.m_text, 0xc, 0);
		m_texts[12]->SetText((wchar_t*) &record, 8, 0);
		float width = m_texts[12]->m_width;
		float available = (end.m_x - start.m_x) - 0.01f;
		if (width > available) {
			scale = (available / width) * scale;
		}
		m_texts[12]->SetScale(scale);
		m_texts[12]->SetText(-1, 0, 0);
		if (!(record.m_unk0x14 < 0.0f)) {
			m_texts[12]->SetText((wchar_t*) &record, 8, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x430ee0
void cHUD::UpdateRacePosition()
{
	if (gpRaceData->m_raceType != tRaceTypeTimeAttack) {
		int index;
		if (gpRaceData->m_raceType == tRaceTypeBattle) {
			cBattleManager* bm = gTheGameManager.m_pBattleManager;
			index = bm->GetFightPosition(m_pRacer);
		}
		else {
			index = m_pCPObjectInfo->GetRacePosition();
		}
		cTextureRect* rect = gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(30 + index);
		m_sprites[13]->SetTextureRect(*rect);
		m_sprites[13]->SetVisibility(1);
		int id = GetSTNDTHTextID(index);
		m_texts[11]->SetText(id, 8, 0);
	}
}

// FUNCTION: LEGORACERS2 0x430f60
void cHUD::UpdateSpeedo()
{
	Vector* velocity = &m_pRacer->GetCurrentMobile()->GetVel();
	float speed = (float) sqrt(velocity->GetLengthSquared()) * g_mpsToMph;
	if (speed < m_currentSpeed) {
		m_schmittTimer = cMobilePhysics::DeltaTime + m_schmittTimer;
	}
	else if (speed > m_currentSpeed) {
		m_schmittTimer = cMobilePhysics::DeltaTime + m_schmittTimer;
	}
	else {
		m_schmittTimer = 0.0f;
	}
	if (m_schmittTimer > 0.15f) {
		m_currentSpeed = speed;
		m_schmittTimer = 0.0f;
	}
	int value;
	if (m_pRacer->m_unk0xdc < 4) {
		value = FloatToInt(m_currentSpeed);
	}
	else {
		value = 0;
	}
	cOverlayTextureManager* table = gTheGameManager.m_pOverlayTextureManager;
	for (int digit = 2; digit >= 0; digit--) {
		cOverlay** sprite = &m_sprites[10 + digit];
		(*sprite)->SetTextureRect(*table->FUN_inline_Entry(30 + value % 10));
		(*sprite)->SetVisibility(1);
		if (digit <= 0) {
			break;
		}
		value /= 10;
	}
}

// GLOBAL: LEGORACERS2 0x530748
const float g_unk0x530748 = 10.0f;

// GLOBAL: LEGORACERS2 0x53074c
const float g_unk0x53074c = 0.5f;

// GLOBAL: LEGORACERS2 0x530750
const float g_unk0x530750 = 0.2f;


// The chase offset of the arrow in front of the camera for the three camera settings.
static inline void FUN_inline_ChaseOffset(Vector* p_offset, int p_setting)
{
	switch (p_setting) {
	case 2:
		*p_offset = g_unk0x56bbd0;
		break;
	case 1:
		*p_offset = g_unk0x56bbe0;
		break;
	case 0:
		*p_offset = g_unk0x56bb78;
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4310a0
void cHUD::UpdateCPArrow(float p_time)
{
	Matrix camMatrix;
	Vector* pos;
	Vector camPos;
	if (gTheGameManager.m_pSecondaryManager->m_pCheatDetector->m_active & 0x400) {
		camMatrix = *FUN_inline_BodyOf(m_pRacer->GetCurrentMobile())->GetMatrix();
		camPos = *FUN_inline_BodyOf(m_pRacer->GetCurrentMobile())->GetPos();
	}
	else {
		camMatrix = *FUN_inline_BodyOf(m_pCamera)->GetMatrix();
		camPos = *FUN_inline_BodyOf(m_pCamera)->GetPos();
	}

	// What the arrow points at: delta is the vector to it, targetPos / targetMatrix its placement.
	Vector delta;
	Vector targetPos;
	Matrix targetMatrix;
	float dist;
	int targetIndex;
	float threshold;
	cFoyerManager* foyer;
	switch (gpRaceData->m_raceType) {
	case tRaceTypeFoyer:
		foyer = gTheGameManager.m_pFoyerManager;
		if (foyer->GetTargetPos(targetPos)) {
			delta = targetPos;
			delta -= *FUN_inline_BodyOf(m_pRacer->GetCurrentMobile())->GetPos();
			dist = delta.GetLength();
			targetIndex = 1;
			targetMatrix = *m_pRacer->GetCurrentMobile()->cObject::m_pPhysicsObject->GetMatrix();
			threshold = 0.0f;
			FUN_inline_SetHidden(pCPArrow, 1);
			break;
		}
		FUN_inline_SetHidden(pCPArrow, 0);
		return;
	case tRaceTypeBattle: {
		cLegoRacer* target = gTheGameManager.m_pBattleManager->GetOpponent(m_pRacer);
		delta = *FUN_inline_BodyOf(target->GetCurrentMobile())->GetPos();
		delta -= *FUN_inline_BodyOf(m_pRacer->GetCurrentMobile())->GetPos();
		Vector direction = delta;
		dist = direction.Normalise();
		targetIndex = 1;
		targetPos = *FUN_inline_BodyOf(target->GetCurrentMobile())->GetPos();
		targetMatrix = *target->GetCurrentMobile()->cObject::m_pPhysicsObject->GetMatrix();
		threshold = target->GetCurrentMobile()->m_pRenderObject->m_pModel->m_radius;
		break;
	}
	default: {
		delta = *m_pCPObjectInfo->GetCPDir();
		dist = m_pCPObjectInfo->m_distance;
		targetIndex = m_pCPObjectInfo->NearestCPIndex;
		cCheckPoint* checkPoint = ((cCheckPointSupervisor*) gTheGameManager.m_pRaceManager->m_unk0x64)->m_checkPoints[targetIndex - 1];
		targetMatrix = *FUN_inline_BodyOf(checkPoint)->GetMatrix();
		targetPos = checkPoint->m_gate.m_centre;
		threshold = checkPoint->m_radius;
		break;
	}
	}

	// Which state the arrow should be in: 2 if it is to hang at the target, 0 if next to the car.
	Vector view;
	int changed = 0;
	int wanted;
	if (cGameManager::GetGameState() == tGSRace && gTheGameManager.m_pRaceManager->m_state != 2) {
		wanted = 0;
	}
	else if (gTheGameManager.m_pSecondaryManager->m_pCheatDetector->m_active & 0x400) {
		wanted = 0;
	}
	else if (dist > 100.0f) {
		wanted = 0;
	}
	else {
		view.FUN_inline_Set(camMatrix.m_m[0][2], camMatrix.m_m[1][2], camMatrix.m_m[2][2]);
		float limit;
		float alignment;
		if (dist < threshold) {
			limit = 0.0f;
			Vector axis;
			axis.FUN_inline_Set(targetMatrix.m_m[0][2], targetMatrix.m_m[1][2], targetMatrix.m_m[2][2]);
			if (delta.Dot(axis) < 0.0f) {
				axis.m_x = -axis.m_x;
				axis.m_y = -axis.m_y;
				axis.m_z = -axis.m_z;
			}
			alignment = (view.m_z * axis.m_z + view.m_y * axis.m_y) + view.m_x * axis.m_x;
		}
		else {
			limit = 0.65f;
			// match-only: named fields + accumulator chain (X16/FX-N1)
			float vx = view.m_x;
			float dy = delta.m_y;
			float dz = delta.m_z;
			alignment = dz * view.m_z;
			alignment += dy * view.m_y;
			alignment += vx * delta.m_x;
		}
		if (alignment < limit) {
			wanted = 0;
		}
		else {
			wanted = 2;
		}
	}

	if (m_arrowCPIndex != targetIndex) {
		m_arrowCPIndex = targetIndex;
		if (m_arrowMode == 2 && wanted == 2) {
			wanted = 1;
		}
	}
	if (m_arrowMode != wanted) {
		changed = 1;
		m_arrowMode = wanted != 0 ? 1 : 3;
	}

	// The new position of the arrow in arrowPos, its axes in right / up / forward.
	Vector arrowPos;
	Vector right;
	Vector up;
	Vector forward;
	int bob = 1;
	float bobSize = 0.0f;
	int state = m_arrowMode;
	if (state == 0) {
		bobSize = g_unk0x53074c;
		FUN_inline_ChaseOffset(&arrowPos, gpRaceData->m_viewportSetup);
		if (gTheGameManager.m_pSecondaryManager->m_pCheatDetector->m_active & 0x400) {
			arrowPos.FUN_inline_Set(camMatrix.m_m[0][2], 0.0f, camMatrix.m_m[2][2]);
			if (gpRaceData->m_gameType == tGameTypeSplitScreen) {
				arrowPos.m_x = arrowPos.m_x * 12.0f;
				arrowPos.m_z = arrowPos.m_z * 12.0f;
			}
			else {
				arrowPos.m_x = arrowPos.m_x * 25.0f;
				arrowPos.m_z = arrowPos.m_z * 25.0f;
			}
			arrowPos.m_x = camPos.m_x + arrowPos.m_x;
			arrowPos.m_y = camPos.m_y;
		}
		else {
			arrowPos *= camMatrix;
			float cy = camPos.m_y;
			arrowPos.m_x = camPos.m_x + arrowPos.m_x;
			arrowPos.m_y = cy + arrowPos.m_y;
		}
		arrowPos.m_z = camPos.m_z + arrowPos.m_z;

		if (gTheGameManager.m_pSecondaryManager->m_pCheatDetector->m_active & 0x400) {
			up = Vector(0.0f, 1.0f, 0.0f);
		}
		else {
			up.FUN_inline_Set(camMatrix.m_m[0][1], camMatrix.m_m[1][1], camMatrix.m_m[2][1]);
		}
		float dx2 = delta.m_x;
		float dy2 = delta.m_y;
		float dz2 = delta.m_z;
		// PAREN: SUMWALK layers on y and z (x87 term and operand order)
		float along = dx2 * up.m_x + (dy2 * up.m_y) + (dz2 * up.m_z);
		Vector offset = up;
		forward = delta;
		offset *= along;
		forward -= offset;
		if ((forward.m_x * forward.m_x + forward.m_z * forward.m_z) + forward.m_y * forward.m_y > 0.001f) {
			forward.Normalise();
		}
		else {
			forward.FUN_inline_Set(camMatrix.m_m[0][2], camMatrix.m_m[1][2], camMatrix.m_m[2][2]);
		}
		right.m_z = forward.m_y * up.m_x - forward.m_x * up.m_y;
		right.m_x = forward.m_z * up.m_y - forward.m_y * up.m_z;
		right.m_y = forward.m_x * up.m_z - forward.m_z * up.m_x;
	}
	else if (state == 2) {
		bobSize = g_unk0x530750;
		if (cGameManager::GetGameState() == tGSRace) {
			arrowPos = *FUN_inline_BodyOf(pCPArrow)->GetPos();
		}
		else {
			arrowPos = g_unk0x56bbc0;
			arrowPos *= targetMatrix;
			arrowPos.m_x = targetPos.m_x + arrowPos.m_x;
			arrowPos.m_y = targetPos.m_y + arrowPos.m_y;
			arrowPos.m_z = targetPos.m_z + arrowPos.m_z;
		}
		up.FUN_inline_Set(camMatrix.m_m[0][2], camMatrix.m_m[1][2], camMatrix.m_m[2][2]);
		up.m_y = 0.0f;
		if (up.m_z * up.m_z + up.m_x * up.m_x > 0.001f) {
			up.Normalise();
		}
		else {
			up = Vector(0.0f, 0.0f, 1.0f);
		}
		forward = Vector(0.0f, -1.0f, 0.0f);
		right = Vector(up.m_z, 0.0f, -up.m_x);
	}
	else {
		bob = 0;
		Vector goal = targetPos;
		if (state == 1) {
			if (cGameManager::GetGameState() == tGSRace) {
				view = g_unk0x56bd18;
			}
			else {
				view = g_unk0x56bbc0;
			}
			view *= targetMatrix;
			view += goal;
		}
		else {
			FUN_inline_ChaseOffset(&view, gpRaceData->m_viewportSetup);
			view *= camMatrix;
			float vx0 = view.m_x;
			view.m_x = camPos.m_x + vx0;
			view.m_y = camPos.m_y + view.m_y;
			view.m_z = camPos.m_z + view.m_z;
		}
		arrowPos = *FUN_inline_BodyOf(pCPArrow)->GetPos();
		if (changed) {
			Vector flight = view;
			flight -= arrowPos;
			float length = flight.GetLength();
			if (length > 0.001f) {
				flight.Normalise();
			}
			else {
				flight = Vector(0.0f, 0.0f, 0.0f);
			}
			m_arrowVel = flight;
			m_arrowVel *= g_unk0x530744;
			m_arrowTimer = length * g_unk0x56bc70;
		}
		Vector step = m_arrowVel;
		step *= p_time;
		arrowPos += step;
		m_arrowTimer = m_arrowTimer - p_time;
		if (m_arrowTimer <= 0.0f) {
			m_arrowTimer = 0.0f;
			m_arrowMode = m_arrowMode != 1 ? 0 : 2;
		}
		up = Vector(0.0f, 1.0f, 0.0f);
		forward = goal;
		forward -= *FUN_inline_BodyOf(pCPArrow)->GetPos();
		forward.m_y = 0.0f;
		if (forward.m_z * forward.m_z + forward.m_x * forward.m_x > 0.001f) {
			forward.Normalise();
		}
		else {
			forward = Vector(0.0f, 0.0f, 1.0f);
		}
		right = Vector(forward.m_z, 0.0f, -forward.m_x);
	}

	Matrix orientation;
	orientation.FUN_inline_SetColumn(0, right);
	orientation.FUN_inline_SetColumn(1, up);
	orientation.FUN_inline_SetColumn(2, forward);
	Quaternion rotation;
	rotation = orientation;
	Quaternion current = *FUN_inline_BodyOf(pCPArrow)->GetRot();
	rotation.LinearInterpolatation(current, rotation, 0.9f);
	if (bob) {
		Vector offset;
		offset.m_x = 0.0f;
		offset.m_y = 0.0f;
		m_arrowTimer = g_unk0x530748 * p_time + m_arrowTimer;
		offset.m_z = sinf(m_arrowTimer) * bobSize;
		Matrix bobMatrix;
		bobMatrix = rotation;
		offset *= bobMatrix;
		arrowPos.m_x = offset.m_x + arrowPos.m_x;
		arrowPos.m_y = offset.m_y + arrowPos.m_y;
		arrowPos.m_z = offset.m_z + arrowPos.m_z;
	}
	FUN_inline_BodyOf(pCPArrow)->SetPos(arrowPos);
	FUN_inline_BodyOf(pCPArrow)->SetRot(rotation);
	pCPArrow->m_onTop = m_arrowMode == 0;
}

// GLOBAL: LEGORACERS2 0x530754
const float g_unk0x530754 = 1.0f;

// FUNCTION: LEGORACERS2 0x431f10
void cHUD::UpdateRageGauge(float p_time)
{
	if (gpRaceData->m_raceType != tRaceTypeTimeAttack) {
		float target = m_pRacer->m_unk0x190;
		if (target > m_rageValue) {
			float value = g_unk0x530754 * p_time + m_rageValue;
			m_rageValue = value;
			if (value > target) {
				m_rageValue = target;
			}
		}
		else if (target < m_rageValue) {
			float value = m_rageValue - g_unk0x530754 * p_time;
			m_rageValue = value;
			if (value < target) {
				m_rageValue = target;
			}
		}
		float fill = m_rageValue;
		cHUDManager* mgr = m_manager;
		sVec2 pos = *mgr->m_positions.GetHUDPosition(6);
		mgr = m_manager;
		sVec2 size = *mgr->m_positions.GetHUDPosition(7);
		size.m_x *= 0.2f;
		m_sprites[8]->SetVisibility(0);
		for (int i = 0; i < 5; i++) {
			if (fill >= 0.2f) {
				m_sprites[3 + i]->SetSize(size);
				m_sprites[3 + i]->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(22 + i));
			}
			else if (fill <= 0.0f) {
				m_sprites[3 + i]->SetSize(size);
				m_sprites[3 + i]->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(21));
			}
			else {
				float frac = fill * 5.0f;
				sVec2 part = size;
				part.m_x = frac * size.m_x;
				m_sprites[3 + i]->SetSize(part);
				cTextureRect rect = *gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(22 + i);
				rect.m_uv[1].m_x = (rect.m_uv[1].m_x - rect.m_uv[0].m_x) * frac;
				rect.m_uv[1].m_x += rect.m_uv[0].m_x;
				m_sprites[3 + i]->SetTextureRect(rect);
				sVec2 rest = pos;
				float partWidth = frac * size.m_x;
				rest.m_x = partWidth + pos.m_x;
				m_sprites[8]->SetPosition(rest);
				sVec2 restSize = size;
				restSize.m_x = size.m_x - part.m_x;
				m_sprites[8]->SetSize(restSize);
				rect = *gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(21);
				rect.m_uv[0].m_x = (rect.m_uv[1].m_x - rect.m_uv[0].m_x) * frac + rect.m_uv[0].m_x;
				m_sprites[8]->SetTextureRect(rect);
				m_sprites[8]->SetVisibility(1);
			}
			m_sprites[3 + i]->SetVisibility(1);
			pos.m_x += size.m_x;
			fill -= 0.2f;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4321f0
void cHUD::UpdateGoldenBrick()
{
	if (gpRaceData->m_adventureMode) {
		cGoldenBrickAwards pair = gTheGameManager.m_pStoryManager->m_unlocks;
		int count = pair.GetNumGoldenBricks();
		String24 buffer;
		sprintf(buffer.m_name, "%d/%d", count, 0x23);
		m_texts[0x10]->SetText((unsigned char*) buffer.m_name, 0xc, 0);
	}
}

// FUNCTION: LEGORACERS2 0x432260
float cHUD::CalcPulseTimeForWeapon(cLegoWeapon* p_weapon)
{
	float value = 0.0f;
	if (p_weapon) {
		value = p_weapon->GetVersionNumber();
	}
	if (value < g_unk0x53076c) {
		value = g_unk0x53076c;
	}
	return value * 0.16666667f;
}

// FUNCTION: LEGORACERS2 0x4322a0
float cHUD::FUN_004322a0(cLegoWeapon* p_weapon)
{
	float twice = g_unk0x53076c + g_unk0x53076c;
	float value = CalcPulseTimeForWeapon(p_weapon);
	float count = (float) FloatToInt((1.0f / twice) * value);
	if (count < 0.00001f) {
		return 0.0f;
	}
	return (((value - (count * twice)) / count) + twice) * 0.5f;
}

// GLOBAL: LEGORACERS2 0x530760
const float g_unk0x530760 = 0.1f;

// GLOBAL: LEGORACERS2 0x530764
const float g_unk0x530764 = 0.3f;

// GLOBAL: LEGORACERS2 0x530768
const float g_unk0x530768 = 0.7f;

// GLOBAL: LEGORACERS2 0x530770
const float g_unk0x530770 = 0.7f;

// GLOBAL: LEGORACERS2 0x530774
const float g_unk0x530774 = 1.1f;


// FUNCTION: LEGORACERS2 0x432310
void cHUD::UpdateWeaponIcon(float p_time)
{
	if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
		return;
	}
	cWeaponsManager* table = gTheGameManager.m_pWeaponsManager;
	cLegoWeapon* player = table->DoesRacerHaveAWeapon((cObject*) m_pRacer);
	int icon = 0;
	int flag;
	int kind = -1;
	if (player) {
		icon = player->m_unk0x180;
		switch (player->m_unk0x184) {
		case 2:
			kind = 0;
			break;
		case 3:
			kind = 1;
			break;
		case 5:
			kind = 2;
			break;
		case 4:
			kind = -1;
			break;
		}
	}
	// The two sprites of the place display: the rectangle of each (-1: unchanged), its alpha and scale.
	int rectA = -1;
	int rectB = -1;
	float alphaA;
	float alphaB = 0.0f;
	float scaleA = 1.0f;
	float scaleB = 1.0f;
	int matched;
	switch (m_weaponMode) {
	case 0:
		if (m_numWeaponsCycled > 10) {
			m_weaponsCycleChangeTime = p_time * 0.1f + m_weaponsCycleChangeTime;
			if (m_weaponsCycleChangeTime > g_unk0x530764) {
				m_weaponsCycleChangeTime = g_unk0x530764;
			}
		}
		flag = 0;
		matched = 0;
		if (kind != 0 && m_weaponTimer > m_weaponsCycleChangeTime) {
			if (m_lastWeaponID == icon) {
				matched = 1;
			}
			else {
				flag = 1;
			}
		}
		if (!matched) {
			if (m_weaponTimer > m_weaponsCycleChangeTime) {
				m_weaponTimer = 0.0f;
				m_numWeaponsCycled = m_numWeaponsCycled + 1;
				rectB = m_lastWeaponID + 7;
				alphaB = g_unk0x530768;
				if (flag) {
					m_lastWeaponID = icon;
				}
				else {
					int limit = 7;
					if (m_lastWeaponID != 0) {
						limit = 6;
					}
					unsigned int next = cRandom::GetRandomWrapper()->m_int1.FUN_inline_Next();
					int value = (int) ((next >> 8) * limit) >> 0x18;
					value = value + 1;
					if (!(value < m_lastWeaponID) && m_lastWeaponID != 0) {
						value = value + 1;
					}
					m_lastWeaponID = value;
				}
				rectA = m_lastWeaponID + 7;
				alphaA = 0.0f;
				p_time = 0.0f;
				if (m_pSFXPowerSpin) {
					m_pSFXPowerSpin->StopSound();
					m_pSFXPowerSpin->StartSound();
				}
			}
			else {
				float alphaFrac = g_unk0x530768 / m_weaponsCycleChangeTime * m_weaponTimer;
				alphaA = alphaFrac;
				alphaB = g_unk0x530768 - alphaFrac;
				m_weaponTimer = p_time + m_weaponTimer;
			}
		}
		else {
			alphaA = 1.0f;
			rectA = icon + 7;
			m_weaponMode = 1;
			m_weaponTimer = 0.0f;
		}
		break;
	case 1:
		if (kind != 1) {
			m_weaponMode = 2;
			m_weaponTimer = 0.0f;
			m_weaponTimerCount = 0;
			m_weaponCountDownTimer = 0.0f;
			m_countDownTime = CalcPulseTimeForWeapon(player);
			float step = FUN_004322a0(player);
			m_pulseTime = step;
			if (step > 0.0f) {
				m_invPulseTime = 1.0f / step;
			}
		}
		alphaA = 1.0f;
		break;
	case 2: {
		int wrapped = 0;
		if (m_pulseTime + m_pulseTime < m_weaponTimer) {
			m_weaponTimer = 0.0f;
			wrapped = 1;
			m_pulseCount = m_pulseCount + 1;
			if (kind != 2) {
				m_weaponCountDownTimer = 0.0f;
				m_countDownTime = g_unk0x53076c;
				m_pulseTime = g_unk0x53076c;
				m_invPulseTime = 1.0f / g_unk0x53076c;
			}
		}
		if (m_weaponCountDownTimer <= 0.0f) {
			int number = m_weaponTimerCount;
			if (number <= 6) {
				rectA = 7;
				if (number != 6) {
					rectA = number + 0xf;
				}
				if (number == 0) {
					rectB = m_lastWeaponID + 7;
				}
				else {
					rectB = number + 0xe;
				}
				m_weaponCountDownTimer = m_countDownTime;
				m_weaponTimerCount = number + 1;
				m_pulseCount = 0;
			}
		}
		float phase = m_invPulseTime * m_weaponTimer * 0.5f;
		float wave = phase + phase;
		if (wave > 1.0f) {
			wave = 2.0f - wave;
		}
		scaleB = scaleA = (g_unk0x530774 - 1.0f) * wave + 1.0f;
		if (m_pulseCount == 0) {
			alphaA = g_unk0x530770 * phase;
			alphaB = (1.0f - phase) * g_unk0x530770;
		}
		else {
			alphaA = g_unk0x530770;
			alphaB = 0.0f;
		}
		m_weaponCountDownTimer = m_weaponCountDownTimer - p_time;
		m_weaponTimer = p_time + m_weaponTimer;
		if (m_weaponTimerCount > 6 && wrapped) {
			m_weaponMode = 3;
			m_weaponTimer = 0.0f;
			m_weaponCountDownTimer = 0.0f;
		}
		break;
	}
	case 3:
		if (m_weaponTimer > 0.2f) {
			m_weaponMode = -1;
			m_weaponTimer = 0.0f;
			alphaA = 1.0f;
		}
		else {
			float pulse = m_weaponTimer * 5.0f;
			alphaA = pulse * (1.0f - g_unk0x530770) + g_unk0x530770;
			m_weaponTimer = p_time + m_weaponTimer;
		}
		break;
	default:
		alphaA = 1.0f;
		rectA = 7;
		if (kind != -1) {
			m_weaponMode = 0;
			m_weaponTimer = 100.0f;
			m_lastWeaponID = 0;
			m_numWeaponsCycled = 0;
			m_weaponsCycleChangeTime = g_unk0x530760;
		}
		break;
	}

	if (rectA != -1) {
		cTextureRect* entry = gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(rectA);
		m_sprites[14]->SetTextureRect(*entry);
	}
	if (rectB != -1) {
		cTextureRect* entry = gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(rectB);
		m_sprites[15]->SetTextureRect(*entry);
	}
	m_sprites[14]->SetAlpha((int) (alphaA * 255.0f));
	m_sprites[15]->SetAlpha((int) (alphaB * 255.0f));
	cHUDManager* mgr = m_manager;
	sVec2 sizeA = *mgr->m_positions.GetHUDPosition(0xd);
	sVec2 sizeB = sizeA;
	sizeA *= scaleA;
	sizeB *= scaleB;
	m_sprites[14]->SetSize(sizeA);
	m_sprites[15]->SetSize(sizeB);
}

// GLOBAL: LEGORACERS2 0x530778
const float g_unk0x530778 = 10.0f;

// GLOBAL: LEGORACERS2 0x53077c
const float g_unk0x53077c = 200.0f;

// GLOBAL: LEGORACERS2 0x530780
const float g_unk0x530780 = 2.0f;

// GLOBAL: LEGORACERS2 0x530784
const float g_unk0x530784 = 0.1f;

// FUNCTION: LEGORACERS2 0x4328d0
void cHUD::UpdateStealWeaponIcons()
{
	int hide = 0;
	cWeaponsManager* table = gTheGameManager.m_pWeaponsManager;
	cLegoWeapon* me = table->DoesRacerHaveAWeapon((cObject*) m_pRacer);
	if (me == 0) {
		hide = 1;
	}
	else {
		if (me->m_unk0x180 != 7) {
			hide = 1;
		}
		if (me->m_unk0x184 != 5 || me->m_unk0x188 != 1) {
			hide = 1;
		}
	}
	for (int i = 0; i < gpRaceData->m_numPlayers; i++) {
		cLegoRacer* car = gpRaceData->m_players[i];
		if (car != m_pRacer) {
			int show = 0;
			cOverlay* sprite = m_sprites[26 + i];
			cLegoWeapon* player;
			sHudScreenPos pos;
			float distance;
			if (!hide && (player = table->DoesRacerHaveAWeapon((cObject*) car)) != 0 && player->m_unk0x184 == 3) {
				cObject* body = car->GetCurrentMobile();
				if (CalcScreenPosOfObject(body, *((sVec2*) &pos), distance) != 0) {
					float clamped = distance;
					if (distance < g_unk0x530778) {
						clamped = g_unk0x530778;
					}
					else if (distance > g_unk0x53077c) {
						clamped = g_unk0x53077c;
					}
					float scale = (g_unk0x530780 * g_unk0x530778) / clamped;
					pos.m_y = pos.m_y - g_unk0x530784 * scale;
					sprite->SetPosition(*((sVec2*) &pos));
					cHUDManager* mgr = m_manager;
					sVec2 size = *mgr->m_positions.GetHUDPosition(0xd);
					size *= scale;
					sprite->SetSize(size);
					sprite->SetTextureRect(*gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(7 + player->m_unk0x180));
					sprite->SetAlpha(0x7f);
					show = 1;
				}
			}
			sprite->SetVisibility(show);
		}
	}
}

// FUNCTION: LEGORACERS2 0x432ae0
void cHUD::UpdateTarget()
{
	int shown = 0;
	cOverlay* sprite = m_sprites[16];
	cLegoWeapon* player = gTheGameManager.m_pWeaponsManager->DoesRacerHaveAWeapon((cObject*) m_pRacer);
	m_texts[15]->SetText(-1, 0, 0);
	if (player) {
		cLegoRacer* car;
		if (player->GetWeaponTarget(car)) {
			sHudScreenPos pos;
			float distance;
			cObject* target = car->GetCurrentMobile();
			if (CalcScreenPosOfObject(target, *((sVec2*) &pos), distance)) {
				sprite->SetPosition(*((sVec2*) &pos));
				shown = 1;
			}
			int place = car->m_unk0x120->GetRacePosition();
			if (place >= 1 && place <= 8) {
				char buffer[8];
				sprintf(buffer, ": %d", place);
				int id = GetSTNDTHTextID(place);
				cTextString* text = m_texts[15];
				text->SetFont(*gTheGameManager.m_pFontManager->m_pFonts[FontHandleHUDNormal]);
				text->SetLayer(4);
				cHUDManager* mgr = m_manager;
				text->SetScale(mgr->m_positions.GetHUDPosition(0x30)->m_x);
				text->SetText(0x347, 8, 0);
				text->CatText((unsigned char*) buffer, 0);
				text->CatText(id, 0);
				mgr = m_manager;
				text->SetPosition(*mgr->m_positions.GetHUDPosition(0x2f), -1);
			}
		}
	}
	sprite->SetVisibility(shown);
}

// GLOBAL: LEGORACERS2 0x530938
const double g_unk0x530938 = 0.001f; // the original widens the float constant

// FUNCTION: LEGORACERS2 0x432c30
int cHUD::CalcScreenPosOfObject(cObject* p_object, sVec2& p_screen, float& p_distance)
{
	m_pCamera->Use();
	if (p_object->IsVisible() != 0 && p_object->m_pPhysicsObject != 0) {
		Vector delta = *((cUnk0x54Pos&) *p_object->m_pPhysicsObject).GetPos();
		Vector* camPos = (*m_pCamera).GetPos();
		delta -= *camPos;
		Matrix transposed;
		transposed.Transpose(*(*m_pCamera).GetMatrix());
		Vector local = delta;
		local *= transposed;
		if (fabs(local.m_z) >= g_unk0x530938) {
			float inverse = 1.0f / local.m_z;
			float x = (gTheGameManager.m_pSecondaryManager->m_pCheatDetector->m_active & 0x800) ? local.m_x * -1.0f : local.m_x;
			p_screen.m_x = x * m_screenProjectionScaleX * inverse + 0.5f;
			p_screen.m_y = 0.5f - local.m_y * m_screenProjectionScaleY * inverse;
			float dist = delta.GetLength();
			p_distance = dist;
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x432d90
void cHUD::ClearHUD()
{
	int i;
	for (i = 0; i < 0x11; i++) {
		if (m_texts[i]) {
			m_texts[i]->SetText(-1, 0, 0);
		}
	}
	for (i = 0; i < 0x3b; i++) {
		if (m_sprites[i]) {
			m_sprites[i]->SetVisibility(0);
		}
	}
	if (pCPArrow) {
		FUN_inline_SetHidden(pCPArrow, 0);
	}
}

// FUNCTION: LEGORACERS2 0x432e00
int cHUD::GetSTNDTHTextID(int p_place)
{
	int result = -1;
	if (p_place > 3) {
		return 0x27;
	}
	if (p_place == 3) {
		return 0x2a;
	}
	if (p_place == 2) {
		return 0x29;
	}
	if (p_place == 1) {
		result = 0x28;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x432e40
cHUDManager::cHUDManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), HUDMode(*(eHUDMode*) &p_desc->m_placement)
{
	for (int i = 0; i < 2; i++) {
		pHUDs[i] = 0;
	}
}

// SYNTHETIC: LEGORACERS2 0x432e90
// cHUDManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x432eb0
cHUDManager::~cHUDManager()
{
}

// FUNCTION: LEGORACERS2 0x432ec0
void cHUDManager::InitialiseObject()
{
	cObject::InitialiseObject();
	m_positions.InitialiseHUDPositions();
	gTheGameManager.m_pOverlayTextureManager->LoadHUDTextures(HUDMode);
	if (HUDMode == HUDModeRace) {
		CalcMapParameters();
	}

	sInitCObject head(cObjectControl(1, 0, 1, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888));
	sHudDesc desc(head, this);
	if (gpRaceData->m_gameType == tGameTypeSplitScreen) {
		m_count = 2;
	}
	else {
		m_count = 1;
	}

	for (int i = 0; i < m_count; i++) {
		char name[0x10];
		sprintf(name, "HUD %d", i);
		desc.m_head.m_name = String24(name);
		cHUD* hud = new cHUD((sObjectDesc*) &desc);
		pHUDs[i] = hud;
		hud->InitialiseObject();
		cObjectControl& flags = pHUDs[i]->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.NoAutoDelete = 1;
	}
}

// FUNCTION: LEGORACERS2 0x433000
void cHUDManager::ShutDownObject()
{
	for (int i = m_count - 1; i >= 0; i--) {
		pHUDs[i]->ShutDownObject();
		delete pHUDs[i];
	}
	gTheGameManager.m_pOverlayTextureManager->RemoveHUDTextures(HUDMode);
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x433050
void cHUDManager::GetHUDForRacer(cLegoRacer* p_car)
{
	for (int i = 0; i < m_count; i++) {
		if (pHUDs[i]->m_hudState == HUDStateInactive) {
			pHUDs[i]->StartHUD(p_car);
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x433090
void cHUDManager::ClearAllHUDs()
{
	for (int i = 0; i < m_count; i++) {
		if (pHUDs[i]->m_hudState != HUDStateInactive) {
			pHUDs[i]->EndHUD();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4330c0
void cHUDManager::SetHUDArrowEnabled(cObject* p_car, int p_flag)
{
	for (int i = 0; i < m_count; i++) {
		if (pHUDs[i]->m_pRacer == p_car) {
			cGreenHudArrowThing* arrow = pHUDs[i]->pCPArrow;
			if (arrow) {
				FUN_inline_SetHidden(arrow, p_flag);
			}
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x433130
void cHUDManager::NotifyBonusHasBeenAwarded()
{
	for (int i = 0; i < m_count; i++) {
		if (pHUDs[i]->m_hudState != HUDStateInactive) {
			pHUDs[i]->SetUpCarUpgrades();
		}
	}
}

// A material colour built from four floats (the arrow's material description).

// FUNCTION: LEGORACERS2 0x433160
void cGreenHudArrowThing::InitialiseObject()
{
	sMaterialInfo material;
	cGeneralMobile::InitialiseObject();
	material.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sMaterialColourValue(2.0f, 2.0f, 2.0f, 2.0f);
	material.m_specular = sMaterialColourValue(0.5f, 0.5f, 0.5f, 0.5f);
	material.m_emissive = sMaterialColourValue(0.75f, 0.75f, 0.75f, 0.75f);
	material.m_power = 10.0f;
	material.m_transparency = 0.0f;
	material.m_transparencyType = tAdditiveAlphaOptimised;
	m_materialIndex = gpRenderer->LoadMaterial(material, 1);
}

// FUNCTION: LEGORACERS2 0x4332b0
void cGreenHudArrowThing::ShutDownObject()
{
	gpRenderer->UnloadMaterial(m_materialIndex);
	cGeneralMobile::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4332d0
void cGreenHudArrowThing::Render()
{
	if (m_renderInAllCameras || gpCurrentCamera == m_pRenderCam) {
		if (IsVisible() == 1) {
			if (m_onTop == 1) {
				SetZTesting(0);
				Vector* centre = &m_pRenderObject->m_bounds->m_centre;
				Vector saved = *centre;
				Matrix matrix;
				matrix = gpCurrentCamera->m_rot;
				Vector dir = Vector(matrix.m_m[0][2], matrix.m_m[1][2], matrix.m_m[2][2]);
				Vector pos = gpCurrentCamera->m_pos;
				pos += dir;
				m_pRenderObject->m_bounds->m_centre = pos;
				m_pRenderObject->Render();
				centre = &m_pRenderObject->m_bounds->m_centre;
				*centre = saved;
				return;
			}
			SetZTesting(1);
			m_pRenderObject->Render();
		}
	}
}

// FUNCTION: LEGORACERS2 0x433400
void cGreenHudArrowThing::SetZTesting(int p_a)
{
	cModel* model = m_pRenderObject->m_pModel;
	int groups = model->m_numGroups;
	for (int i = 0; i < groups; i++) {
		sModelGroup* group = &model->m_groups[i];
		cRenderGroup* meshes = group->m_meshes;
		int numMeshes = group->m_numMeshes;
		for (int j = 0; j < numMeshes; j++) {
			((sHudMeshFlags*) &meshes[j].m_flags.m_word)->m_unk3 = (p_a == 0);
			meshes[j].FUN_inline_SetMaterial(m_materialIndex);
		}
	}
}

// Documented stubs: the bodies are not decompiled yet (see notes/workers/g40.md).

// SYNTHETIC: LEGORACERS2 0x473b10
// cBoulderObject::`scalar deleting destructor'
