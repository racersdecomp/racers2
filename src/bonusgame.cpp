// The unit's own copies of the gamestatics.h statics below carry the original's names (and so its layout order):
// keep the header's copies out so they are not emitted twice.
#define GAMESTATICS_H

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x534540
static const float c_unk0x534540 = 3.1415927f;
#define LR2_UNIT_PI c_unk0x534540

#include "bonusgame.h"

#include "bonusarctic.h"
#include "bonusdino.h"
#include "bonusmars.h"
#include "bonuspeople.h"
#include "bonuspickup.h"
#include "bonusxalax.h"
#include "cutscene.h"
#include "gamemanager.h"
#include "hud.h"


inline int* cBonusConfig::GetHUDPosition(int p_id)
{
	return (int*) ((cHUDPositions*) this)->GetHUDPosition(p_id);
}

#include "random.h"

#include <math.h>
#include <stdio.h>

// match-only: one class-static data member DECLARATION ahead of the functions = +1 on the unit-wide
// $S/$E counter (rule D35), which gives the init guards the original numbers and so the original .bss
// order of this unit (tools/staticorder.py solve). Missing habit: the original headers declare class
// statics (cMobilePhysics::DeltaTime and friends) that ours model as plain globals. No storage, no code.
struct sBonusGameGuardCount {
	static int s_counter;
};

// 0x4964d0 / 0x4964e0: the maths.h 2 pi initialiser of this unit (g_twoPi copy at 0x5784b0).

// GLOBAL: LEGORACERS2 0x534544
const float c_unk0x534544 = 2.237f;
// GLOBAL: LEGORACERS2 0x534548
const float c_unk0x534548 = 3.6f;
// GLOBAL: LEGORACERS2 0x53454c
const float c_unk0x53454c = 0.25f;
// GLOBAL: LEGORACERS2 0x534550
const float c_unk0x534550 = 0.8f;
// GLOBAL: LEGORACERS2 0x534554
const float c_unk0x534554 = 0.25f;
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
// GLOBAL: LEGORACERS2 0x549348
float g_unk0x549348 = 0.5f;
// GLOBAL: LEGORACERS2 0x54934c
float g_unk0x54934c[] = {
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
#define BONUS_DESC_ARGS 2, String24("NoName"), String24(g_unk0x553888)

// Statics with dynamic initialisers, in the order of their initialiser functions (jmp thunk +
// 0x496500, 0x496520, 0x496550, 0x496580, 0x4965b0, 0x4965e0, 0x496610, 0x496640, 0x496670 and
// 0x4966a0; the thunks and initialisers are compiler-generated).
// GLOBAL: LEGORACERS2 0x5784b8
String24 g_unk0x5784b8 = String24("noname");
// GLOBAL: LEGORACERS2 0x578250
float g_unk0x578250 = 1.0f / g_unk0x549348;
// GLOBAL: LEGORACERS2 0x5784a0
float g_unk0x5784a0 = 1.0f / c_unk0x53454c;
// GLOBAL: LEGORACERS2 0x578378
float g_unk0x578378 = c_unk0x534550 * 3.0f - c_unk0x534550;
// GLOBAL: LEGORACERS2 0x57824c
float g_unk0x57824c = 1.0f / c_unk0x534554;
// GLOBAL: LEGORACERS2 0x5784a8
sVec2 g_unk0x5784a8(0.02f, 0.026666667f);
// GLOBAL: LEGORACERS2 0x578254
sBonusColour g_unk0x578254;
// GLOBAL: LEGORACERS2 0x578498
sBonusColour g_unk0x578498;
// GLOBAL: LEGORACERS2 0x57849c
sBonusColour g_unk0x57849c;
// Description of every bonus game object (only the head is read by cObject's constructor).
// GLOBAL: LEGORACERS2 0x578218
sObjectDescHeader g_unk0x578218(BONUS_DESC_ARGS);

// FUNCTION: LEGORACERS2 0x496700
cBonusGameManager::cBonusGameManager()
	: cObject(9, (sObjectDesc*) &g_unk0x578218, 0), m_unk0x128(0)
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
cBonusGameManager* FUN_00496760(int p_type)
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
// (voices m_unk0xe4 / e8 / ec); 0x496de0 - 0x496e00 are the atexit destructors of those statics.
// FUNCTION: LEGORACERS2 0x496860
void cBonusGameManager::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		sOverlayTextDesc textDesc;
		m_unk0x100 = g_overlayManager.GetTextString(&textDesc, -1);
		sVec2 pos(0.5f, 0.5f);
		m_unk0x100->SetPosition(&pos, -1);
		m_unk0x100->SetFont((cFont*) g_unk0x5544c4->m_font);

		static sSoundDesc s_scoreDesc("BONUS_SCORE", "game data\\sounds\\common\\checkpt.vag", "noname");
		static sSoundDesc s_guardDesc("BONUS_GUARD", "game data\\sounds\\weapons\\ststeal.vag", "noname");
		static sSoundDesc s_timerDesc("TIMER_WARN", "game data\\sounds\\common\\timeout.vag", "noname");
		s_scoreDesc.m_unk0xd8 = 0;
		s_guardDesc.m_unk0xd8 = 0;
		s_timerDesc.m_unk0xd8 = 0;

		cSoundManagerBase* sound = FUN_004af2f0(1);
		sound->VTable0x34(&s_scoreDesc, this, 0);
		sound->VTable0x34(&s_guardDesc, this, 0);
		sound->VTable0x34(&s_timerDesc, this, 0);
		m_unk0xe4 = sound->VTable0x44(this, &String24("BONUS_SCORE"));
		m_unk0xe8 = sound->VTable0x44(this, &String24("BONUS_GUARD"));
		m_unk0xec = sound->VTable0x44(this, &String24("TIMER_WARN"));
	}

	cObject::InitialiseObject();
	m_unk0xf8 = 8;
}

// FUNCTION: LEGORACERS2 0x496e10
void cBonusGameManager::ShutDownObject()
{
	cObject::ShutDownObject();
	cPS2SoundInterface* sound = FUN_004af2f0(1);
	sound->VTable0x3c(m_unk0xec);
	sound->VTable0x3c(m_unk0xe8);
	sound->VTable0x3c(m_unk0xe4);
	m_unk0x100->Free();
	VTable0x64();
}

// FUNCTION: LEGORACERS2 0x496e70
int cBonusGameManager::VTable0x18(float p_time)
{
	switch (m_unk0xf8) {
	case 0:
		return StateIntro(p_time);
	case 1:
		return StatePressWhenReady(p_time);
	case 2:
		return VTable0x7c(p_time);
	case 3:
		return StateEndPause(p_time);
	case 4:
		return StateOutro(p_time);
	case 5:
		break;
	case 6:
		return StatePostAwardMenu(p_time);
	case 7:
		return 0;
	}
	return 0;
}

// Inline wrapper: its float parameter stays on the FPU stack until the call.
inline void FUN_inline_BonusHud(int p_a, float p_b)
{
	g_unk0x5544a0->m_unk0x58->ScreenFade(p_a, p_b);
}

// FUNCTION: LEGORACERS2 0x496f00
void cBonusGameManager::VTable0x54(int p_flag)
{
	FUN_inline_BonusHud(2, c_unk0x534558);
	FUN_004af2f0(1)->VTable0x2c(0);
	m_unk0xfc = 0;
	m_unk0x6c = 0;
	m_unk0x74 = 0;
	m_unk0x78 = 0;
	m_unk0x7c = p_flag;
	m_unk0x60 = 0;
	m_unk0xf0 = 0;
	m_unk0xe0 = gpRaceData->m_karts[0];
	g_unk0x554480->GetHUDForRacer((cHudCar*) m_unk0xe0);
	m_unk0xe0->m_unk0xa8->SetCameraActive();
	m_unk0xe0->FreezePlayer(1);

	if (gpRaceData->m_unk0x04 != 0) {
		const char* name = "bonus_intro_2";
		if (p_flag == 0) {
			name = "bonus_intro_1";
		}
		m_unk0xf4 = FUN_0047f990(name);
	}
	else {
		m_unk0xf4 = 0;
	}

	if (FUN_004b4a60("/script")) {
		char script[0x20];
		FUN_004b4a80("/script", script, 0x1f);
		m_unk0xf4 = FUN_0047f990(script);
	}

	if (m_unk0xf4 != 0) {
		m_unk0xf4->Activate((cCutsceneTarget*) m_unk0xe0, 1);
		m_unk0xf8 = 0;
	}
	else {
		g_unk0x554490->FUN_0045faf0(0, 4, -1.0f, 0);
		m_unk0xf8 = 1;
		m_unk0xe0->FreezePlayer(1);
		m_unk0x158 = 0;
	}

	FUN_inline_GetFrameTimer()->ResetTimer(0);
}

// FUNCTION: LEGORACERS2 0x497090
void cBonusGameManager::VTable0x58()
{
	g_unk0x5543f8.StopMusic();
	g_unk0x554480->ClearAllHUDs();
	FUN_inline_BonusHud(2, c_unk0x534558);
	FUN_004af2f0(1)->VTable0x50(2);
	m_unk0xfc = 0;
	m_unk0x6c = 0;
	m_unk0x74 = 0;
	m_unk0x78 = 0;
	m_unk0x60 = 0;
	m_unk0xf0 = 0;
	m_unk0xe0 = gpRaceData->m_karts[0];
	g_unk0x554480->GetHUDForRacer((cHudCar*) m_unk0xe0);
	m_unk0xe0->m_unk0xa8->SetCameraActive();
	m_unk0xe0->FreezePlayer(1);
	FUN_inline_GetFrameTimer()->ResetTimer(0);
	g_unk0x5543f8.ReinitialiseObjectsAndManagers();
	InitMapHUDItems();
	InitScoreHUDItems();
	VTable0x80();
	g_unk0x554490->FUN_0045faf0(0, 4, -1.0f, 0);
	m_unk0xf8 = 1;
	m_unk0x158 = 0;
	m_unk0xe0->FreezePlayer(1);
	FUN_004af2f0(1)->VTable0x2c(0);
}

// FUNCTION: LEGORACERS2 0x4971d0
void cBonusGameManager::VTable0x5c(int p_a)
{
	g_unk0x5543f8.StopMusic();
	g_unk0x554480->ClearAllHUDs();
	g_unk0x5543f8.DestroyTrack();

	if (gpRaceData->m_unk0x04 == 0 || (p_a != 0 && m_unk0xf8 == 7)) {
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		m_unk0xf8 = 8;
		return;
	}

	gpRaceData->m_unk0x08 = 7;
	FUN_inline_Unk554470()->SetRaceData();
	int pending = gpRaceData->m_unk0x0c;
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
	g_unk0x554458 = pending;
	m_unk0xf8 = 8;
}

// FUNCTION: LEGORACERS2 0x497280
void cBonusGameManager::FUN_00497280()
{
	m_unk0xf8 = 6;
	m_unk0xfc = 0;
	g_unk0x554480->NotifyBonusHasBeenAwarded();
}

// FUNCTION: LEGORACERS2 0x4972a0
int cBonusGameManager::StateIntro(float p_time)
{
	if (m_unk0xf4->IsRunning() == 0) {
		m_unk0xf8 = 1;
		m_unk0x158 = 0;
		m_unk0xe0->FreezePlayer(1);
		g_unk0x554490->FUN_0045faf0(0, 4, -1.0f, 0);
		return 1;
	}
	return 0;
}

// Returned by value: the original keeps the (dead) store into the return temporary, a 4-byte slot below
// `state` (notes/vc6_layout.md A).
struct sButtonBits {
	int m_bits;
};

inline sButtonBits FUN_inline_ButtonBits(sControllerState* p_state)
{
	sButtonBits b;
	b.m_bits = (p_state->m_buttonsHi << 8) | p_state->m_buttonsLo;
	return b;
}

// FUNCTION: LEGORACERS2 0x497300
int cBonusGameManager::StatePressWhenReady(float p_time)
{
	sControllerState state;
	gpControlInterface->ReadController(m_unk0xe0, &state, 0, 1);

	if (FUN_inline_ButtonBits(&state).m_bits == 0) {
		if (m_unk0x158 == 0) {
			m_unk0x158 = 1;
			return 1;
		}
	}
	else if (m_unk0x158 != 0) {
		((cGameManager*) &g_unk0x5543f8)->PlayMusic(3, 1);
		gpInputSystem->VTable0x00(1);
		m_unk0xf8 = 2;
		m_unk0xe0->FreezePlayer(0);
		g_unk0x554490->FUN_00460070();
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4973c0
int cBonusGameManager::VTable0x7c(float p_time)
{
	m_unk0x64 = m_unk0x64 - p_time;
	if (m_unk0x64 < g_unk0x54934c[m_unk0xf0]) {
		m_unk0xec->VTable0x1c(2.0f);
		m_unk0xec->VTable0x34();
		m_unk0xf0++;
	}

	if (m_unk0x64 < 0.0f) {
		m_unk0x64 = 0;
		m_unk0x5c = 0;
		PrepareEndState(0x8b);
	}

	if (m_unk0x74 >= m_unk0x58) {
		m_unk0x5c = 1;
		PrepareEndState(0x23);
	}

	if (m_unk0x78 != 0) {
		Vector target = m_unk0x88;
		Vector* pos = m_unk0xe0->VTable0x54();
		target -= *pos;
		float distSq = target.FUN_inline_LengthSq();
		if (distSq < c_unk0x534568) {
			m_unk0x6c = m_unk0x6c - p_time;
			if (m_unk0x6c < 0.0f) {
				m_unk0x6c = c_unk0x53456c;
				VTable0x78();
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4974f0
void cBonusGameManager::VTable0x78()
{
	cBonusPickup** pickups = m_unk0x98;
	cBonusPickup* pickup;
	int i;

	for (i = 0; i < m_unk0xd8; i++, pickups++) {
		pickup = *pickups;
		if (pickup->m_unk0x180 == 2) {
			goto found;
		}
	}
	return;

found:
	m_unk0xe4->VTable0x34();
	Vector from = *m_unk0xe0->VTable0x54();
	Vector to = m_unk0x88;
	from.m_y = from.m_y + 2.0f;
	to.m_y = to.m_y + 6.0f;
	pickup->SetState(3, &from, &to);
	m_unk0x78--;
	m_unk0x74++;
}

// Random float in [-10, 10): the generator's float state is stepped and its mantissa bits
// reinterpreted.
inline float FUN_inline_BonusRandom(cRandomFloat* p_random)
{
	unsigned int bits;
	p_random->m_seed = p_random->m_mul * p_random->m_seed + p_random->m_add;
	bits = (p_random->m_mask & p_random->m_seed) | *(unsigned int*) &p_random->m_scale;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x4975b0
void cBonusGameManager::VTable0x6c()
{
	m_unk0xe8->VTable0x34();

	cBonusPickup** pickups = m_unk0x98;
	int i = 0;
	if (0 < m_unk0xd8) {
		do {
			cBonusPickup* pickup = *pickups;
			if (pickup->m_unk0x180 == 2) {
				Vector* pos = m_unk0xe0->VTable0x54();
				Vector spawn;
				Vector up;
				spawn.m_x = pos->m_x;
				spawn.m_y = pos->m_y;
				spawn.m_z = pos->m_z;
				up.m_x = 0.0f;
				up.m_y = 1.0f;
				up.m_z = 0.0f;
				sMatrix33 m;
				m.FUN_004a4d30(m_unk0xe0->m_unk0x1f8->GetRot());
				up.FUN_004a4e00(m);
				float sx = spawn.m_x;
				spawn.m_x = sx + up.m_x;
				float sy = spawn.m_y;
				spawn.m_y = sy + up.m_y;
				float sz = spawn.m_z;
				spawn.m_z = sz + up.m_z;
				pickup->SetPos(&spawn);

				Vector velocity;
				float vy = c_unk0x534570;
				velocity.m_y = vy;
				velocity.m_x = ((FUN_inline_BonusRandom(&GetRandomWrapper()->m_float1) - 1.0f) - 0.5f) * c_unk0x534570 * 2.0f;
				velocity.m_z = ((FUN_inline_BonusRandom(&GetRandomWrapper()->m_float1) - 1.0f) - 0.5f) * c_unk0x534570 * 2.0f;
				*(Vector*) ((char*) pickup + 0x100) = velocity;
				pickup->m_unk0xc0 = velocity;
				m_unk0x78--;
				pickup->SetState(4, 0, 0);
			}
			i++;
			pickups++;
		} while (i < m_unk0xd8);
	}
}

// FUNCTION: LEGORACERS2 0x497780
int cBonusGameManager::FUN_00497780()
{
	int result = 0;
	sBonusRecord* record = (sBonusRecord*) gpGameData->FUN_inline_Records()->FUN_0040afe0(gpRaceData->m_unk0x0c, m_unk0x7c);
	int bits = *(int*) &record->m_unk0x14;
	float time = *(float*) &bits;
	float limit = m_unk0x68 - m_unk0x64;

	if (time < 0.0f || limit < time) {
		sBonusRecord copy;
		result = 1;
		copy.m_name = gpGameData->m_controls.m_names[0];
		copy.m_unk0x14 = limit;
		gpGameData->FUN_inline_Records()->FUN_0040af90(gpRaceData->m_unk0x0c, m_unk0x7c, (const sTableEntry*) &copy);
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x497820
void cBonusGameManager::PrepareEndState(int p_a)
{
	if (m_unk0x5c == 1) {
		FUN_00497780();
	}

	m_unk0xf8 = 3;
	m_unk0x100->FUN_004b3b10(p_a, 1, 0);
	sVec2 pos(0.5f, 0.5f);
	m_unk0x100->SetPosition(&pos, -1);
	m_unk0xfc = 0;
	m_unk0xe0->SetIgnoreControllerInputs(1);
	m_unk0xe0->VTable0x74(1);
	gpInputSystem->VTable0x00(0);
}

// FUNCTION: LEGORACERS2 0x4978b0
int cBonusGameManager::StateEndPause(float p_time)
{
	p_time = p_time + m_unk0xfc;
	m_unk0xfc = p_time;

	if (p_time < c_unk0x53455c) {
		m_unk0x100->SetVisibility((int) (p_time * 3.0f) & 1);
		return 1;
	}

	m_unk0xf4 = 0;
	if (gpRaceData->m_unk0x04 != 0) {
		if (m_unk0x5c != 0) {
			m_unk0x60 = g_unk0x554484->NotifyBonusGameWon();
			if (m_unk0x60 != 0) {
				m_unk0xf4 = FUN_0047f990("bonus_win");
			}
		}
		else {
			m_unk0xf4 = FUN_0047f990("bonus_lose");
		}
	}

	if (m_unk0xf4 != 0) {
		m_unk0xf4->Activate((cCutsceneTarget*) m_unk0xe0, 1);
		m_unk0xf8 = 4;
	}
	else {
		if (m_unk0x5c == 0 || m_unk0x60 == 0) {
			FUN_inline_Unk554470()->StartMenu(0x29);
			m_unk0xf8 = 7;
		}
		else {
			m_unk0xf8 = 5;
			FUN_inline_Unk554470()->StartMenu(0x30);
			m_unk0xe0->SetIgnoreControllerInputs(1);
			m_unk0xe0->VTable0x74(1);
		}
	}
	m_unk0x100->SetVisibility(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4979d0
int cBonusGameManager::StateOutro(float p_time)
{
	if (m_unk0xf4->IsRunning() == 0) {
		m_unk0xe0->SetIgnoreControllerInputs(1);
		m_unk0xe0->VTable0x74(1);
		if (m_unk0x5c == 0 || m_unk0x60 == 0) {
			FUN_inline_Unk554470()->StartMenu(0x29);
			m_unk0xf8 = 7;
			return 1;
		}
		m_unk0xf8 = 5;
		FUN_inline_Unk554470()->StartMenu(0x30);
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x497a50
int cBonusGameManager::StatePostAwardMenu(float p_time)
{
	p_time = p_time + m_unk0xfc;
	m_unk0xfc = p_time;
	if (p_time > c_unk0x534560) {
		FUN_inline_Unk554470()->StartMenu(0x29);
		m_unk0xf8 = 7;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x497a90
void cBonusGameManager::SetUpHUD(sBonusHudSetup* p_setup)
{
	m_unk0x104 = p_setup->m_unk0x00;
	m_unk0x10c = p_setup->m_unk0x08;
	m_unk0x110 = p_setup->m_unk0x0c;
	m_unk0x114 = p_setup->m_unk0x10;
	m_unk0x118 = p_setup->m_unk0x14;
	m_unk0x11c = p_setup->m_unk0x18;
	m_unk0x108 = p_setup->m_unk0x04;
	m_unk0x124 = p_setup->m_unk0x1c;
	VTable0x60();
	InitMapHUDItems();
	InitScoreHUDItems();
	VTable0x80();
}

// FUNCTION: LEGORACERS2 0x497b10
void cBonusGameManager::InitMapHUDItems()
{
	cBonusConfig* config = (cBonusConfig*) &g_unk0x554480->m_positions;
	*(sVec2*) &m_unk0x12c = *(sVec2*) config->GetHUDPosition(0x41);
	*(sVec2*) &m_unk0x134 = *(sVec2*) config->GetHUDPosition(0x42);

	Vector extent;
	sUnk0x4faef0Owner* bounds;
	bounds = (sUnk0x4faef0Owner*) gpRaceData->m_unk0x48;
	m_unk0x13c = bounds->FUN_004c4140(&extent)->m_x;
	m_unk0x140 = bounds->FUN_004c4140(&extent)->m_z;
	m_unk0x144 = 1.0f / (bounds->FUN_004c41a0(&extent)->m_x - m_unk0x13c);
	m_unk0x148 = 1.0f / (bounds->FUN_004c41a0(&extent)->m_z - m_unk0x140);
	VTable0x8c();
}

// FUNCTION: LEGORACERS2 0x497be0
void cBonusGameManager::InitScoreHUDItems()
{
	cBonusConfig* config = (cBonusConfig*) &g_unk0x554480->m_positions;
	m_unk0x11c->SetPosition((sVec2*) config->GetHUDPosition(0x45), -1);
	cFont* font = FUN_inline_FontHolder()->m_unk0x0c;
	m_unk0x11c->SetFont(font);
	m_unk0x11c->SetLayer(4);
	float* scale = (float*) config->GetHUDPosition(0x46);
	m_unk0x120 = *scale;
	m_unk0x118->SetPosition((sVec2*) config->GetHUDPosition(0x43));
	m_unk0x118->SetSize((sVec2*) config->GetHUDPosition(0x44));
	m_unk0x118->SetTexturePage(m_unk0x84);
}

// The sprite loops of VTable0x80: the position / size scratch is four floats.
struct sBonusSpriteStep {
	float m_pos[2];
	float m_size[2];
};

// FUNCTION: LEGORACERS2 0x497c80
void cBonusGameManager::VTable0x80()
{
	cBonusConfig* config = (cBonusConfig*) &g_unk0x554480->m_positions;
	sBonusSpriteStep step;
	*(sVec2*) step.m_pos = *(sVec2*) config->GetHUDPosition(0x47);
	*(sVec2*) step.m_size = *(sVec2*) config->GetHUDPosition(0x48);

	for (int i = 0; i < 5; i++) {
		cOverlay* sprite = m_unk0x104[i];
		sprite->SetTexturePage(m_unk0x80);
		sprite->SetPosition((sVec2*) step.m_pos);
		sprite->SetSize((sVec2*) step.m_size);
		sprite->SetVisibility(0);
		step.m_pos[0] = step.m_size[0] + step.m_pos[0] + c_unk0x534564;
	}
}

// FUNCTION: LEGORACERS2 0x497d20
void cBonusGameManager::FUN_00497d20()
{
	char text[16];
	sprintf(text, "%d/%d", m_unk0x74, m_unk0x58);
	m_unk0x11c->FUN_004b3b70(text, 0, 0);
	m_unk0x11c->SetScale(m_unk0x120);
	m_unk0x118->SetVisibility(1);
}

// FUNCTION: LEGORACERS2 0x497d80
void cBonusGameManager::VTable0x84()
{
	float screen[2];
	sMatrix33 m;

	int i = 0;
	if (0 < m_unk0xd8) {
		do {
			if (m_unk0x98[i]->m_unk0x180 == 1) {
				cOverlay* sprite = m_unk0x10c[i];
				sprite->SetVisibility(1);
				GetMapDotPosition((sVec2*) screen, m_unk0x98[i]->GetPos());
				sprite->SetPosition((sVec2*) screen);
			}
			else {
				m_unk0x10c[i]->SetVisibility(0);
			}
			i++;
		} while (i < m_unk0xd8);
	}

	GetMapDotPosition((sVec2*) screen, m_unk0xe0->VTable0x54());
	m.FUN_004a4d30(m_unk0xe0->VTable0x58());
	m_unk0x110->SetAngle((float) atan2(m.m_m[0][2], -m.m_m[2][2]) - c_unk0x534540 * 0.5f);
	m_unk0x110->SetPosition((sVec2*) screen);
	m_unk0x110->SetVisibility(1);

	if (m_unk0x94 != 0) {
		GetMapDotPosition((sVec2*) screen, &m_unk0x88);
		m_unk0x114->SetPosition((sVec2*) screen);
		m_unk0x114->SetVisibility(1);
	}
	else {
		m_unk0x114->SetVisibility(0);
	}
	m_unk0x108->SetVisibility(1);
}

// FUNCTION: LEGORACERS2 0x497ee0
void cBonusGameManager::VTable0x88()
{
	int i = 0;
	if (0 < m_unk0x78) {
		do {
			cOverlay* sprite = m_unk0x104[i];
			sprite->SetVisibility(1);
			sprite->SetTexturePage(m_unk0x84);
			i++;
		} while (i < m_unk0x78);
	}

	i = m_unk0x78;
	if (i < m_unk0x70) {
		do {
			cOverlay* sprite = m_unk0x104[i];
			sprite->SetVisibility(1);
			sprite->SetTexturePage(m_unk0x80);
			i++;
		} while (i < m_unk0x70);
	}
}

// FUNCTION: LEGORACERS2 0x497f50
void cBonusGameManager::VTable0x60()
{
	m_unk0x14c = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\arrow.tga", 0, -1, 1, 1);
	m_unk0x150 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\pickup.tga", 0, -1, 1, 1);
	m_unk0x154 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\target.tga", 0, -1, 1, 1);

	m_unk0x110->SetColour((unsigned int*) &g_unk0x578254);
	m_unk0x110->SetSize(&g_unk0x5784a8);
	m_unk0x110->SetTexturePage(m_unk0x14c);
	m_unk0x114->SetColour((unsigned int*) &g_unk0x57849c);
	m_unk0x114->SetSize(&g_unk0x5784a8);
	m_unk0x114->SetTexturePage(m_unk0x154);

	for (int i = 0; i < 16; i++) {
		cOverlay* sprite = m_unk0x10c[i];
		sprite->SetColour((unsigned int*) &g_unk0x578498);
		sprite->SetSize(&g_unk0x5784a8);
		sprite->SetTexturePage(m_unk0x150);
		sprite->SetVisibility(0);
	}
	m_unk0x128 = 1;
}

// FUNCTION: LEGORACERS2 0x498070
void cBonusGameManager::VTable0x64()
{
	if (m_unk0x128 != 0) {
		g_renderer->UnloadTexture(m_unk0x14c, 1);
		g_renderer->UnloadTexture(m_unk0x150, 1);
		g_renderer->UnloadTexture(m_unk0x154, 1);
		g_renderer->UnloadTexture(m_unk0x84, 1);
		g_renderer->UnloadTexture(m_unk0x80, 1);
		g_renderer->UnloadTexture(m_unk0x124, 1);
	}
}

// FUNCTION: LEGORACERS2 0x498100
void cBonusGameManager::FUN_00498100()
{
	FUN_00497d20();
	VTable0x84();
	VTable0x88();
}

// FUNCTION: LEGORACERS2 0x498120
void cBonusGameManager::VTable0x8c()
{
	m_unk0xd8 = 0;
	while (1) {
		char name[16];
		sprintf(name, "pickup%i", m_unk0xd8);
		cBonusPickup* pickup = (cBonusPickup*) FUN_004a37f0(&String24(name), 0, 0);
		if (pickup == 0) {
			break;
		}
		m_unk0x98[m_unk0xd8] = pickup;
		pickup->SetState(1, 0, 0);
		m_unk0xd8++;
	}

	cBonusPickup* target = (cBonusPickup*) FUN_004a37f0(&String24("target"), 1, 0);
	m_unk0x88 = *target->GetPos();
}

// FUNCTION: LEGORACERS2 0x4981d0
void cBonusGameManager::GetMapDotPosition(sVec2* p_out, Vector* p_pos)
{
	float z = (1.0f - (p_pos->m_z - m_unk0x140) * m_unk0x148) - 0.5f;
	z = -z;
	z = (z + 0.5f) * 0.8f + 0.05f;
	float a = z * m_unk0x134;
	float x = (((p_pos->m_x - m_unk0x13c) * m_unk0x144) - 0.5f) + 0.5f;
	x = x * 0.8f + 0.05f;
	float b = x * m_unk0x138;
	sVec2 off(a, b);
	p_out->m_x = m_unk0x12c;
	p_out->m_y = m_unk0x130;
	*p_out += off;
}

// Returns 8 for every index below 5. The name is a guess.
// FUNCTION: LEGORACERS2 0x498270
int FUN_00498270(int p_index)
{
	int table[5] = { 8, 8, 8, 8, 8 };
	return table[p_index];
}
