#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "bonusgame.h"
#include "fontset.h"
#include "unk447190.h"

#include "bonusarctic.h"
#include "bonusdino.h"
#include "bonusmars.h"
#include "bonuspeople.h"
#include "bonuspickup.h"
#include "bonusxalax.h"
#include "cutscene.h"
#include "unk554470.h"
#include "unk5544a8.h"
#include "gamemanager.h"
#include "hud.h"




#include "random.h"
#include "terrain2.h"
#include "gameprogress.h"
#include "soundmanager.h"
#include "camera.h"
#include "secondaryfxmanager.h"
#include "gameflow.h"

#include <math.h>
#include <stdio.h>

// 0x4964d0 / 0x4964e0: the maths.h 2 pi initialiser of this unit (DOUBLE_PI copy at 0x5784b0).

// GLOBAL: LEGORACERS2 0x534558
const float c_unk0x534558 = 1.0f;
// GLOBAL: LEGORACERS2 0x53455c
const float c_unk0x53455c = 5.0f;
// GLOBAL: LEGORACERS2 0x534560
const float c_unk0x534560 = 3.0f;
// GLOBAL: LEGORACERS2 0x534564
const float c_unk0x534564 = 0.01f;
// GLOBAL: LEGORACERS2 0x534568
const float c_unk0x534568 = 500.0f;
// GLOBAL: LEGORACERS2 0x53456c
const float c_unk0x53456c = 0.5f;
// GLOBAL: LEGORACERS2 0x534570
const float c_unk0x534570 = 10.0f;

// Tables in .data (0x549348 ...). The countdown table is indexed by the warning beeps already
// played; its entries are the times left (seconds) at which a warning sounds.
// GLOBAL: LEGORACERS2 0x54934c
float TimeGateValues[] = {
	30.0f, 25.0f, 20.0f, 15.0f, 13.0f, 11.0f, 9.0f, 7.0f, 5.0f, 4.0f, 3.0f, 2.5f, 2.0f, 1.66f, 1.33f, 1.0f, 0.75f, 0.5f,
	0.25f, 0.0f, -1.0f,
	// 21 more values follow in the original (not read by this code; kept for the layout).
	1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.4f, 1.6f, 1.6f, 1.8f, 1.8f, 1.8f, 2.0f, 2.0f, 2.0f, 2.0f,
	0.5f, -1.0f
};

// A four byte colour whose constructor sets all channels to 255 (three instances, 0x578254,
// 0x578498 and 0x57849c).
struct sBonusColour {
	sBonusColour()
	{
		m_r = 0xff;
		m_g = 0xff;
		m_b = 0xff;
		m_a = 0xff;
	}

	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

// The constructor arguments are a macro because reccmp takes the last identifier followed by a
// parenthesis in a GLOBAL declaration as the variable's name.
#define BONUS_DESC_ARGS cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)

// Statics with dynamic initialisers, in the order of their initialiser functions (jmp thunk +
// 0x496500, 0x496520, 0x496550, 0x496580, 0x4965b0, 0x4965e0, 0x496610, 0x496640, 0x496670 and
// 0x4966a0; the thunks and initialisers are compiler-generated).
// GLOBAL: LEGORACERS2 0x5784a8
const sVec2 g_unk0x5784a8(0.02f, 0.026666667f);
// GLOBAL: LEGORACERS2 0x578254
sBonusColour g_unk0x578254;
// GLOBAL: LEGORACERS2 0x578498
sBonusColour g_unk0x578498;
// GLOBAL: LEGORACERS2 0x57849c
sBonusColour g_unk0x57849c;
// Description of every bonus game object (only the head is read by cObject's constructor).
// GLOBAL: LEGORACERS2 0x578218
sInitCObject g_unk0x578218(BONUS_DESC_ARGS);

// FUNCTION: LEGORACERS2 0x496700
cBonusGameManager::cBonusGameManager()
	: cObject(tGeneral, (sObjectDesc*) &g_unk0x578218, 0), m_bTexturesAreLoaded(0)
{
}

// SYNTHETIC: LEGORACERS2 0x496730
// cBonusGameManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x496750
cBonusGameManager::~cBonusGameManager()
{
}

// Creates the bonus game of a type: 0 cSandyBonusGame, 1 cArcticBonusGame, 2 cAdventurersBonusGame, 3 0x498420,
// anything else 0x4982c0. The name is a guess.
// FUNCTION: LEGORACERS2 0x496760
cBonusGameManager* cBonusGameManager::Build(int p_type)
{
	cBonusGameManager* game;

	switch (p_type) {
	case 0:
		game = new cSandyBonusGame;
		break;
	case 1:
		game = new cArcticBonusGame;
		break;
	case 2:
		game = new cAdventurersBonusGame;
		break;
	case 3:
		game = new cMarsBonusGame;
		break;
	default:
		game = new cCarCrazeBonusGame;
	}

	game->InitialiseObject();
	return game;
}

// Initialises the HUD text and, in three function-local static sound descriptions ("BONUS_SCORE"
// checkpt.vag, "BONUS_GUARD" ststeal.vag, "TIMER_WARN" timeout.vag), the sounds played by the game
// (voices m_pScoreSound / e8 / ec); 0x496de0 - 0x496e00 are the atexit destructors of those statics.
// FUNCTION: LEGORACERS2 0x496860
void cBonusGameManager::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		sTextStringProps textDesc;
		m_pEndString = g_overlayManager.GetTextString(textDesc, -1);
		sVec2 pos(0.5f, 0.5f);
		m_pEndString->SetPosition(pos, -1);
		m_pEndString->SetFont(*gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenuTitle]);

		static sInitSoundEffect s_scoreDesc("BONUS_SCORE", "game data\\sounds\\common\\checkpt.vag", "noname");
		static sInitSoundEffect s_guardDesc("BONUS_GUARD", "game data\\sounds\\weapons\\ststeal.vag", "noname");
		static sInitSoundEffect s_timerDesc("TIMER_WARN", "game data\\sounds\\common\\timeout.vag", "noname");
		s_scoreDesc.m_unk0xd8 = 0;
		s_guardDesc.m_unk0xd8 = 0;
		s_timerDesc.m_unk0xd8 = 0;

		cSoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		sound->SfxAddSound(&s_scoreDesc, this, 0);
		sound->SfxAddSound(&s_guardDesc, this, 0);
		sound->SfxAddSound(&s_timerDesc, this, 0);
		m_pScoreSound = sound->SfxGetSound(this, &String24("BONUS_SCORE"));
		m_pGuardSound = sound->SfxGetSound(this, &String24("BONUS_GUARD"));
		m_pTimerSound = sound->SfxGetSound(this, &String24("TIMER_WARN"));
	}

	cObject::InitialiseObject();
	m_state = tBonusStateQuit;
}

// FUNCTION: LEGORACERS2 0x496e10
void cBonusGameManager::ShutDownObject()
{
	cObject::ShutDownObject();
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sound->SfxRemoveSound(m_pTimerSound);
	sound->SfxRemoveSound(m_pGuardSound);
	sound->SfxRemoveSound(m_pScoreSound);
	m_pEndString->Free();
	FreeTextures();
}

// FUNCTION: LEGORACERS2 0x496e70
int cBonusGameManager::UpdateObject(float p_time)
{
	switch (m_state) {
	case tBonusStateIntro:
		return StateIntro(p_time);
	case tBonusStatePressWhenReady:
		return StatePressWhenReady(p_time);
	case tBonusStateActive:
		return StateActive(p_time);
	case tBonusStateEndPause:
		return StateEndPause(p_time);
	case tBonusStateOutro:
		return StateOutro(p_time);
	case tBonusStateBonusAwardMenu:
		break;
	case tBonusStatePostAwardMenu:
		return StatePostAwardMenu(p_time);
	case tBonusStatePostRaceMenu:
		return 0;
	}
	return 0;
}

// Starts a screen fade. An inline helper in the original: its by-value float parameter is the fld / fstp copy at
// both call sites (a direct call pushes the constant). op64: restored with a real name (UNSURE-NAME).
inline void FadeScreen(int p_mode, float p_time)
{
	gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(p_mode, p_time);
}

// FUNCTION: LEGORACERS2 0x496f00
void cBonusGameManager::Begin(int p_flag)
{
	FadeScreen(2, c_unk0x534558);
	cSoundInterface::GetSoundSystem(1)->MasterPauseSounds(0);
	m_timer = 0;
	m_dropTimer = 0;
	m_score = 0;
	m_numCarriedItems = 0;
	m_difficulty = p_flag;
	m_bBonusAwarded = 0;
	m_timeGate = 0;
	m_pRacer = (cLegoNormalRacer*) gpRaceData->m_pRacer[0];
	gTheGameManager.m_pHUDManager->GetHUDForRacer(m_pRacer);
	m_pRacer->m_unk0xa8->SetCameraActive();
	m_pRacer->FreezePlayer(1);

	if (gpRaceData->m_adventureMode != 0) {
		const char* name = "bonus_intro_2";
		if (p_flag == 0) {
			name = "bonus_intro_1";
		}
		m_pScript = cEventList::GetEventList(name);
	}
	else {
		m_pScript = 0;
	}

	if (FUN_004b4a60("/script")) {
		char script[0x20];
		GetForceFeedbackDevice("/script", script, 0x1f);
		m_pScript = cEventList::GetEventList(script);
	}

	if (m_pScript != 0) {
		m_pScript->Activate(m_pRacer, 1);
		m_state = tBonusStateIntro;
	}
	else {
		gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCType0, tNPCText4, -1.0f, 0);
		m_state = tBonusStatePressWhenReady;
		m_pRacer->FreezePlayer(1);
		m_debounced = 0;
	}

	FUN_inline_GetFrameTimer()->ResetTimer(0);
}

// FUNCTION: LEGORACERS2 0x497090
void cBonusGameManager::Restart()
{
	gTheGameManager.StopMusic();
	gTheGameManager.m_pHUDManager->ClearAllHUDs();
	FadeScreen(2, c_unk0x534558);
	cSoundInterface::GetSoundSystem(1)->FlushCache(2);
	m_timer = 0;
	m_dropTimer = 0;
	m_score = 0;
	m_numCarriedItems = 0;
	m_bBonusAwarded = 0;
	m_timeGate = 0;
	m_pRacer = (cLegoNormalRacer*) gpRaceData->m_pRacer[0];
	gTheGameManager.m_pHUDManager->GetHUDForRacer(m_pRacer);
	m_pRacer->m_unk0xa8->SetCameraActive();
	m_pRacer->FreezePlayer(1);
	FUN_inline_GetFrameTimer()->ResetTimer(0);
	gTheGameManager.ReinitialiseObjectsAndManagers();
	InitMapHUDItems();
	InitScoreHUDItems();
	InitCarriedHUDItems();
	gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCType0, tNPCText4, -1.0f, 0);
	m_state = tBonusStatePressWhenReady;
	m_debounced = 0;
	m_pRacer->FreezePlayer(1);
	cSoundInterface::GetSoundSystem(1)->MasterPauseSounds(0);
}

// FUNCTION: LEGORACERS2 0x4971d0
void cBonusGameManager::QuitBonus(int p_a)
{
	gTheGameManager.StopMusic();
	gTheGameManager.m_pHUDManager->ClearAllHUDs();
	gTheGameManager.DestroyTrack();

	if (gpRaceData->m_adventureMode == 0 || (p_a != 0 && m_state == tBonusStatePostRaceMenu)) {
		gTheGameManager.m_gameState = tGSDestroyWorld;
		gTheGameManager.m_waiting = 0;
		m_state = tBonusStateQuit;
		return;
	}

	gpRaceData->m_raceType = tRaceTypeFoyer;
	FUN_inline_Unk554470()->SetRaceData();
	int pending = gpRaceData->m_worldID;
	gTheGameManager.m_gameState = tGSDestroyWorld;
	gTheGameManager.m_waiting = 0;
	gTheGameManager.m_nextWorld = pending;
	m_state = tBonusStateQuit;
}

// FUNCTION: LEGORACERS2 0x497280
void cBonusGameManager::CheckForNewRecordTime()
{
	m_state = tBonusStatePostAwardMenu;
	m_timer = 0;
	gTheGameManager.m_pHUDManager->NotifyBonusHasBeenAwarded();
}

// FUNCTION: LEGORACERS2 0x4972a0
int cBonusGameManager::StateIntro(float p_time)
{
	if (m_pScript->IsRunning() == 0) {
		m_state = tBonusStatePressWhenReady;
		m_debounced = 0;
		m_pRacer->FreezePlayer(1);
		gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCType0, tNPCText4, -1.0f, 0);
		return 1;
	}
	return 0;
}

// Returned by value: the original keeps the (dead) store into the return temporary, a 4-byte slot below
// `state` (notes/vc6_layout.md A).
struct sButtonBits {
	int m_bits;
};

inline sButtonBits GetButtonBits(sRawInput* p_state)
{
	sButtonBits b;
	b.m_bits = (p_state->m_buttons[0] << 8) | p_state->m_buttons[1];
	return b;
}

// FUNCTION: LEGORACERS2 0x497300
int cBonusGameManager::StatePressWhenReady(float p_time)
{
	sRawInput state;
	gpControlInterface->ReadController(m_pRacer, state, 0, 1);

	if (GetButtonBits(&state).m_bits == 0) {
		if (m_debounced == 0) {
			m_debounced = 1;
			return 1;
		}
	}
	else if (m_debounced != 0) {
		gTheGameManager.PlayMusic(tMusicBonus, 1);
		gpInputSystem->SwitchAllForceFeedback(1);
		m_state = tBonusStateActive;
		m_pRacer->FreezePlayer(0);
		gTheGameManager.m_pNPCTextManager->RemoveNPCText();
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4973c0
int cBonusGameManager::StateActive(float p_time)
{
	m_gameTimer = m_gameTimer - p_time;
	if (m_gameTimer < TimeGateValues[m_timeGate]) {
		m_pTimerSound->SetPitch(2.0f);
		m_pTimerSound->StartSound();
		m_timeGate++;
	}

	if (m_gameTimer < 0.0f) {
		m_gameTimer = 0;
		m_bSuccess = 0;
		PrepareEndState(0x8b);
	}

	if (m_score >= m_targetScore) {
		m_bSuccess = 1;
		PrepareEndState(0x23);
	}

	if (m_numCarriedItems != 0) {
		Vector target = m_vTargetPos;
		Vector* pos = m_pRacer->GetPosition();
		target -= *pos;
		float distSq = target.GetLengthSquared();
		if (distSq < c_unk0x534568) {
			m_dropTimer = m_dropTimer - p_time;
			if (m_dropTimer < 0.0f) {
				m_dropTimer = c_unk0x53456c;
				DropPickup();
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4974f0
void cBonusGameManager::DropPickup()
{
	cGeneralMobile** pickups = m_pickups;
	cBonusPickup* pickup;
	int i;

	for (i = 0; i < m_numPickups; i++, pickups++) {
		pickup = (cBonusPickup*) *pickups;
		if (pickup->m_unk0x180 == 2) {
			goto found;
		}
	}
	return;

found:
	m_pScoreSound->StartSound();
	Vector from = *m_pRacer->GetPosition();
	Vector to = m_vTargetPos;
	from.m_y = from.m_y + 2.0f;
	to.m_y = to.m_y + 6.0f;
	pickup->SetState(3, &from, &to);
	m_numCarriedItems--;
	m_score++;
}

// FUNCTION: LEGORACERS2 0x4975b0
void cBonusGameManager::DropAllPickups()
{
	m_pGuardSound->StartSound();

	cGeneralMobile** pickups = m_pickups;
	int i = 0;
	if (0 < m_numPickups) {
		do {
			cBonusPickup* pickup = (cBonusPickup*) *pickups;
			if (pickup->m_unk0x180 == 2) {
				Vector spawn = *m_pRacer->GetPosition();
				Vector up(0.0f, 1.0f, 0.0f);
				Matrix m;
				m = *(((cBonusPerson*) m_pRacer->m_unk0x1f8)->GetRot());
				up *= m;
				spawn.m_x += up.m_x;
				spawn.m_y += up.m_y;
				spawn.m_z += up.m_z;
				pickup->SetPos(spawn);

				Vector velocity;
				float vy = c_unk0x534570;
				velocity.m_y = vy;
				float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next();
				float rx = r - 1.0f;
				velocity.m_x = (rx - 0.5f) * c_unk0x534570 * 2.0f;
				velocity.m_z = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f - 0.5f) * c_unk0x534570 * 2.0f;
				pickup->cMobilePhysics::m_p = velocity;
				pickup->GetVel() = velocity;
				m_numCarriedItems--;
				pickup->SetState(4, 0, 0);
			}
			i++;
			pickups++;
		} while (i < m_numPickups);
	}
}

// FUNCTION: LEGORACERS2 0x497780
int cBonusGameManager::UpdateScoreHUDItems()
{
	int result = 0;
	sBonusRecord* record = (sBonusRecord*) gpGameData->FUN_inline_Records()->GetBestBonusTime(gpRaceData->m_worldID, m_difficulty);
	int bits = *(int*) &record->m_unk0x14;
	float time = *(float*) &bits;
	float limit = m_startTime - m_gameTimer;

	if (time < 0.0f || limit < time) {
		sBonusRecord copy;
		result = 1;
		copy.m_name = gpGameData->m_controls.m_names[0];
		copy.m_unk0x14 = limit;
		gpGameData->FUN_inline_Records()->SetBestRaceTime(gpRaceData->m_worldID, m_difficulty, (const sTableEntry*) &copy);
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x497820
void cBonusGameManager::PrepareEndState(int p_a)
{
	if (m_bSuccess == 1) {
		UpdateScoreHUDItems();
	}

	m_state = tBonusStateEndPause;
	m_pEndString->SetText(p_a, 1, 0);
	sVec2 pos(0.5f, 0.5f);
	m_pEndString->SetPosition(pos, -1);
	m_timer = 0;
	m_pRacer->SetIgnoreControllerInputs(1);
	m_pRacer->StopPlayerMoving(1);
	gpInputSystem->SwitchAllForceFeedback(0);
}

// FUNCTION: LEGORACERS2 0x4978b0
int cBonusGameManager::StateEndPause(float p_time)
{
	p_time = p_time + m_timer;
	m_timer = p_time;

	if (p_time < c_unk0x53455c) {
		m_pEndString->SetVisibility((int) (p_time * 3.0f) & 1);
		return 1;
	}

	m_pScript = 0;
	if (gpRaceData->m_adventureMode != 0) {
		if (m_bSuccess != 0) {
			m_bBonusAwarded = gTheGameManager.m_pStoryManager->NotifyBonusGameWon();
			if (m_bBonusAwarded != 0) {
				m_pScript = cEventList::GetEventList("bonus_win");
			}
		}
		else {
			m_pScript = cEventList::GetEventList("bonus_lose");
		}
	}

	if (m_pScript != 0) {
		m_pScript->Activate(m_pRacer, 1);
		m_state = tBonusStateOutro;
	}
	else {
		if (m_bSuccess == 0 || m_bBonusAwarded == 0) {
			FUN_inline_Unk554470()->StartMenu(tMenuPostRace);
			m_state = tBonusStatePostRaceMenu;
		}
		else {
			m_state = tBonusStateBonusAwardMenu;
			FUN_inline_Unk554470()->StartMenu(tMenuBonusAward);
			m_pRacer->SetIgnoreControllerInputs(1);
			m_pRacer->StopPlayerMoving(1);
		}
	}
	m_pEndString->SetVisibility(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4979d0
int cBonusGameManager::StateOutro(float p_time)
{
	if (m_pScript->IsRunning() == 0) {
		m_pRacer->SetIgnoreControllerInputs(1);
		m_pRacer->StopPlayerMoving(1);
		if (m_bSuccess == 0 || m_bBonusAwarded == 0) {
			FUN_inline_Unk554470()->StartMenu(tMenuPostRace);
			m_state = tBonusStatePostRaceMenu;
			return 1;
		}
		m_state = tBonusStateBonusAwardMenu;
		FUN_inline_Unk554470()->StartMenu(tMenuBonusAward);
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x497a50
int cBonusGameManager::StatePostAwardMenu(float p_time)
{
	p_time = p_time + m_timer;
	m_timer = p_time;
	if (p_time > c_unk0x534560) {
		FUN_inline_Unk554470()->StartMenu(tMenuPostRace);
		m_state = tBonusStatePostRaceMenu;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x497a90
void cBonusGameManager::SetUpHUD(sBonusGameHUDItems& p_items)
{
	m_ppCarriedOverlays = p_items.m_ppCarriedOverlays;
	m_ppPickupOverlays = p_items.m_ppPickupOverlays;
	m_pPlayerOverlay = p_items.m_pPlayerOverlay;
	m_pTargetOverlay = p_items.m_pTargetOverlay;
	m_pScoreOverlay = p_items.m_pScoreOverlay;
	m_pScoreString = p_items.m_pScoreString;
	m_pMapOverlay = p_items.m_pMapOverlay;
	m_mapTexture = p_items.m_mapTexture;
	LoadTextures();
	InitMapHUDItems();
	InitScoreHUDItems();
	InitCarriedHUDItems();
}

// FUNCTION: LEGORACERS2 0x497b10
void cBonusGameManager::InitMapHUDItems()
{
	cHUDPositions* config = &gTheGameManager.m_pHUDManager->m_positions;
	*(sVec2*) &m_mapOrigin.m_x = *config->GetHUDPosition(0x41);
	*(sVec2*) &m_mapSize.m_x = *config->GetHUDPosition(0x42);

		cTerrain2* bounds;
	bounds = gpRaceData->m_pBaseTerrain;
	m_terrainMinx = bounds->GetPmin().m_x;
	m_terrainMinz = bounds->GetPmin().m_z;
	m_invTerrainSizex = 1.0f / (bounds->GetPmax().m_x - m_terrainMinx);
	m_invTerrainSizez = 1.0f / (bounds->GetPmax().m_z - m_terrainMinz);
	LoadPickups();
}

// FUNCTION: LEGORACERS2 0x497be0
void cBonusGameManager::InitScoreHUDItems()
{
	cHUDManager* hud = gTheGameManager.m_pHUDManager;
	m_pScoreString->SetPosition(*hud->m_positions.GetHUDPosition(0x45), -1);
	cFont* font = FUN_inline_FontHolder()->m_pFonts[FontHandleHUDNormal];
	m_pScoreString->SetFont(*font);
	m_pScoreString->SetLayer(4);
	float* scale = (float*) hud->m_positions.GetHUDPosition(0x46);
	m_scoreStringScale = *scale;
	m_pScoreOverlay->SetPosition(*hud->m_positions.GetHUDPosition(0x43));
	m_pScoreOverlay->SetSize(*hud->m_positions.GetHUDPosition(0x44));
	m_pScoreOverlay->SetTexturePage(m_pickupIconOn);
}

// The sprite loops of VTable0x80: the position / size scratch is four floats.
struct sBonusSpriteStep {
	float m_pos[2];
	float m_size[2];
};

// FUNCTION: LEGORACERS2 0x497c80
void cBonusGameManager::InitCarriedHUDItems()
{
	cHUDPositions* config = &gTheGameManager.m_pHUDManager->m_positions;
	sBonusSpriteStep step;
	*(sVec2*) step.m_pos = *config->GetHUDPosition(0x47);
	*(sVec2*) step.m_size = *config->GetHUDPosition(0x48);

	for (int i = 0; i < 5; i++) {
		cOverlay* sprite = m_ppCarriedOverlays[i];
		sprite->SetTexturePage(m_pickupIconOff);
		sprite->SetPosition(*((sVec2*) step.m_pos));
		sprite->SetSize(*(sVec2*) step.m_size);
		sprite->SetVisibility(0);
		step.m_pos[0] = step.m_size[0] + step.m_pos[0] + c_unk0x534564;
	}
}

// FUNCTION: LEGORACERS2 0x497d20
void cBonusGameManager::UpdateHUD()
{
	char text[16];
	sprintf(text, "%d/%d", m_score, m_targetScore);
	m_pScoreString->SetText((unsigned char*) text, 0, 0);
	m_pScoreString->SetScale(m_scoreStringScale);
	m_pScoreOverlay->SetVisibility(1);
}

// FUNCTION: LEGORACERS2 0x497d80
void cBonusGameManager::UpdateMapHUDItems()
{
	float screen[2];
	Matrix m;

	int i = 0;
	if (0 < m_numPickups) {
		do {
			if (((cBonusPickup*) m_pickups[i])->m_unk0x180 == 1) {
				cOverlay* sprite = m_ppPickupOverlays[i];
				sprite->SetVisibility(1);
				GetMapDotPosition(*((sVec2*) screen), *m_pickups[i]->GetPos());
				sprite->SetPosition(*((sVec2*) screen));
			}
			else {
				m_ppPickupOverlays[i]->SetVisibility(0);
			}
			i++;
		} while (i < m_numPickups);
	}

	GetMapDotPosition(*((sVec2*) screen), *m_pRacer->GetPosition());
	m = *m_pRacer->GetOrientation();
	m_pPlayerOverlay->SetAngle((float) atan2(m.m_m[0][2], -m.m_m[2][2]) - g_pi * 0.5f);
	m_pPlayerOverlay->SetPosition(*((sVec2*) screen));
	m_pPlayerOverlay->SetVisibility(1);

	if (m_bShowTarget != 0) {
		GetMapDotPosition(*((sVec2*) screen), m_vTargetPos);
		m_pTargetOverlay->SetPosition(*((sVec2*) screen));
		m_pTargetOverlay->SetVisibility(1);
	}
	else {
		m_pTargetOverlay->SetVisibility(0);
	}
	m_pMapOverlay->SetVisibility(1);
}

// FUNCTION: LEGORACERS2 0x497ee0
void cBonusGameManager::UpdateCarriedHUDItems()
{
	int i = 0;
	if (0 < m_numCarriedItems) {
		do {
			cOverlay* sprite = m_ppCarriedOverlays[i];
			sprite->SetVisibility(1);
			sprite->SetTexturePage(m_pickupIconOn);
			i++;
		} while (i < m_numCarriedItems);
	}

	i = m_numCarriedItems;
	if (i < m_maxCarriedItems) {
		do {
			cOverlay* sprite = m_ppCarriedOverlays[i];
			sprite->SetVisibility(1);
			sprite->SetTexturePage(m_pickupIconOff);
			i++;
		} while (i < m_maxCarriedItems);
	}
}

// FUNCTION: LEGORACERS2 0x497f50
void cBonusGameManager::LoadTextures()
{
	m_playerTexture = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\arrow.tga", 0, -1, 1, 1);
	m_pickupTexture = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\pickup.tga", 0, -1, 1, 1);
	m_targetTexture = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\target.tga", 0, -1, 1, 1);

	m_pPlayerOverlay->SetColour(*(const cBGRA*) &g_unk0x578254);
	m_pPlayerOverlay->SetSize(g_unk0x5784a8);
	m_pPlayerOverlay->SetTexturePage(m_playerTexture);
	m_pTargetOverlay->SetColour(*(const cBGRA*) &g_unk0x57849c);
	m_pTargetOverlay->SetSize(g_unk0x5784a8);
	m_pTargetOverlay->SetTexturePage(m_targetTexture);

	for (int i = 0; i < 16; i++) {
		cOverlay* sprite = m_ppPickupOverlays[i];
		sprite->SetColour(*(const cBGRA*) &g_unk0x578498);
		sprite->SetSize(g_unk0x5784a8);
		sprite->SetTexturePage(m_pickupTexture);
		sprite->SetVisibility(0);
	}
	m_bTexturesAreLoaded = 1;
}

// FUNCTION: LEGORACERS2 0x498070
void cBonusGameManager::FreeTextures()
{
	if (m_bTexturesAreLoaded != 0) {
		gpRenderer->UnloadTexture(m_playerTexture, 1);
		gpRenderer->UnloadTexture(m_pickupTexture, 1);
		gpRenderer->UnloadTexture(m_targetTexture, 1);
		gpRenderer->UnloadTexture(m_pickupIconOn, 1);
		gpRenderer->UnloadTexture(m_pickupIconOff, 1);
		gpRenderer->UnloadTexture(m_mapTexture, 1);
	}
}

// FUNCTION: LEGORACERS2 0x498100
void cBonusGameManager::FUN_00498100()
{
	UpdateHUD();
	UpdateMapHUDItems();
	UpdateCarriedHUDItems();
}

// FUNCTION: LEGORACERS2 0x498120
void cBonusGameManager::LoadPickups()
{
	m_numPickups = 0;
	while (1) {
		char name[16];
		sprintf(name, "pickup%i", m_numPickups);
		cBonusPickup* pickup = (cBonusPickup*) cObject::GetcObject(String24(name), 0, 0);
		if (pickup == 0) {
			break;
		}
		m_pickups[m_numPickups] = pickup;
		pickup->SetState(1, 0, 0);
		m_numPickups++;
	}

	cBonusPickup* target = (cBonusPickup*) cObject::GetcObject(String24("target"), 1, 0);
	m_vTargetPos = *target->GetPos();
}

// FUNCTION: LEGORACERS2 0x4981d0
void cBonusGameManager::GetMapDotPosition(sVec2& p_out, const Vector& p_pos)
{
	float z = (1.0f - (p_pos.m_z - m_terrainMinz) * m_invTerrainSizez) - 0.5f;
	z = -z;
	z = (z + 0.5f) * 0.8f + 0.05f;
	float a = z * m_mapSize.m_x;
	float x = (((p_pos.m_x - m_terrainMinx) * m_invTerrainSizex) - 0.5f) + 0.5f;
	x = x * 0.8f + 0.05f;
	float b = x * m_mapSize.m_y;
	sVec2 off(a, b);
	p_out.m_x = m_mapOrigin.m_x;
	p_out.m_y = m_mapOrigin.m_y;
	p_out += off;
}

// Returns 8 for every index below 5. The name is a guess.
// FUNCTION: LEGORACERS2 0x498270
int GetNumberOfRacers(int p_index)
{
	int table[5] = { 8, 8, 8, 8, 8 };
	return table[p_index];
}
