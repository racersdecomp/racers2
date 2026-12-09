#include "speedconv.h"
#include "racestart.h"
#include "gamestatics.h"
#include "racemanager.h"
#include "fontset.h"
#include "mathmacros.h"

#include "battlemanager.h"

#include "aisupervisor.h"
#include "checkpoint.h"
#include "cinematicmanager.h"
#include "controller.h"
#include "cutscene.h"
#include "debug.h"
#include "effectsmanager.h"
#include "fade.h"
#include "gamenet.h"
#include "gamemgr.h"
#include "gameflow.h"
#include "gameprogress.h"
#include "generalmobile.h"
#include "gameview.h"
#include "attractmode.h"
#include "hud.h"
#include "maths.h"
#include "pickupmanager.h"
#include "random.h"
#include "secondaryfxmanager.h"
#include "soundmanager.h"
#include "startlights.h"
#include "stubs.h"
#include "terrain.h"

// Static initialisers: 0x40b8d0 (2 pi, from maths.h), 0x40b8f0, 0x40b920, 0x40b950 (the "noname"
// name), 0x40b970 and 0x40b9a0 (constants derived from the unit's own values).

// GLOBAL: LEGORACERS2 0x52f72c
const float g_k0x52f72c = 5.0f;

// GLOBAL: LEGORACERS2 0x52f734
const float g_k0x52f734 = 0.03f;
// GLOBAL: LEGORACERS2 0x52f738
const float g_k0x52f738 = 3.0f;
// GLOBAL: LEGORACERS2 0x52f73c
const float g_k0x52f73c = 1.0f;

// The vtable of cRaceManager (0x52f740) comes between these two groups of constants.

const float g_k0x52f794 = 60.0f;
// GLOBAL: LEGORACERS2 0x52f798
const float g_k0x52f798 = 120.0f;
// GLOBAL: LEGORACERS2 0x52f79c
const float g_k0x52f79c = 1e+11f;
const float g_k0x52f7a0 = 1.1f;
// External linkage: slizerdisk.cpp's angle table reads this constant. A plain namespace-scope const is
// file-local in C++, so that reference used to resolve to a zero autostub (eq1: 0x48be10 stored 0).
extern const float g_k0x52f7a4;
// GLOBAL: LEGORACERS2 0x52f7a4
const float g_k0x52f7a4 = -0.25f;
// GLOBAL: LEGORACERS2 0x52f7a8
const float g_k0x52f7a8 = 99999.9f;

extern cUnk0x67a090 g_unk0x67a090;

inline cCheckPointObjectInfo* FUN_inline_RaceState(int p_index)
{
	return gpRaceData->FUN_inline_Racer(p_index)->m_unk0x120;
}

// The best race time of car p_index.
inline float FUN_inline_RaceTime(int p_index)
{
	float t = FUN_inline_RaceState(p_index)->m_timer->m_lastLap;
	return t;
}

// FUNCTION: LEGORACERS2 0x40b9c0
cRaceManager::cRaceManager(sInitCObject* p_desc)
	: cObject(9, (sObjectDesc*) p_desc, 0), m_time(0), m_unk0x60(0), m_unk0x64(0), m_unk0x6c(0), m_state(10)
{
}

// SYNTHETIC: LEGORACERS2 0x40ba10
// cRaceManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x40ba30
cRaceManager::~cRaceManager()
{
}

// FUNCTION: LEGORACERS2 0x40ba40
void cRaceManager::InitialiseObject()
{
	cObject::InitialiseObject();
	sStartLightsManagerDesc desc(sInitCObject(sObjectFlags(2), &String24("Start of Race Manager"), &String24(g_unk0x553888)));
	m_unk0x6c = new cStartOfRace((sObjectDesc*) &desc);
	m_unk0x6c->InitialiseObject();
	sObjectFlags& flags = m_unk0x6c->m_flags;
	flags.m_bit22 = 1;
}

// FUNCTION: LEGORACERS2 0x40baf0
void cRaceManager::ShutDownObject()
{
	if (m_unk0x6c) {
		m_unk0x6c->ShutDownObject();
		if (m_unk0x6c) {
			delete m_unk0x6c;
		}

		m_unk0x6c = 0;
	}

	cObject::ShutDownObject();
}

// The first five dwords of a record (the name).
struct sRmName20 {
	int m_v[5];
};

// FUNCTION: LEGORACERS2 0x40bb20
int cRaceManager::UpdateObject(float p_time)
{
	int i;
	int count;

	m_time = ((p_time + m_time)); // match-only DOUBLE-PAREN: likely FLOAT(x)

	switch (m_state) {
	case 0: {
		float fade = g_k0x52f73c;
		g_unk0x5544a0->m_pScreenFades->ScreenFade(2, fade);
		cCheckPointSupervisor* cps = m_unk0x64;
		sGameState* gs = gpRaceData;
		int loop = gs->m_unk0x08 == 5;
		cps->m_laps = gs->m_unk0x14;
		cps->m_loop = loop;
		m_unk0x70 = 0;
		// The mode as an if/else local (a global-pass web, LP5 / fx15): `(m_unk0x60 != 0) + 1` in the
		// argument is a local round-robin temp and turns the scratch registers of this block.
		int mode;
		if (m_unk0x60 != 0) {
			mode = 2;
		}
		else {
			mode = 1;
		}
		g_unk0x67a090.SetMobileReplayCheckerMode(mode);
		if (FUN_004b4a60("/loadcontroldata")) {
			gpControlInterface->LoadController(0, sFileName("ControlData.dat").m_name);
			m_unk0x60 = 1;
		}

		if (m_unk0x60 == 0 && gpRaceData->m_unk0x08 == 6) {
			g_unk0x554484->SetStoryRaceDifficulty();
		}

		int v = m_unk0x60;
		FUN_inline_GetFrameTimer()->ResetTimer(v);
		g_unk0x5543f8.ReinitialiseObjectsAndManagers();
		SetCinematicsEnabled(m_unk0x60 != 0 || gpRaceData->m_unk0x08 == 8);

		if (gpRaceData->m_unk0x00 == 2) {
			gpNetworkManager->VTable0x84(1);
		}

		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			g_unk0x5543f8.SetHumanInputRecorded(gpRaceData->m_players[i], m_unk0x60 == 0);
			gpRaceData->FUN_inline_Racer(i)->SetIgnoreControllerInputs(0);
		}

		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			if (gpRaceData->FUN_inline_Racer(i)->m_unk0x68 == 1) {
				g_unk0x554480->GetHUDForRacer(gpRaceData->m_players[i]);
			}
		}

		cSoundInterface::GetSoundSystem(1)->VTable0x2c(0);
		g_unk0x5543f8.PlayMusic(1, (gpRaceData->m_unk0x10 != 5 ? -2 : 0) + 3);
		cStartOfRace* lights = m_unk0x6c;
		lights->m_state = 0;
		lights->m_time = 0;
		m_state = 1;
		m_time = 0;
		m_unk0x64->ResetTimers();
		v = m_unk0x60;
		FUN_inline_GetFrameTimer()->ResetTimer(v);
		return 1;
	}
	case 1:
		if (m_unk0x6c->m_state == 5) {
			if (m_unk0x60 == 0 && gpRaceData->m_unk0x08 != 8) {
				gpInputSystem->VTable0x00(1);
			}

			m_unk0x64->ResetTimers();
			m_unk0x64->StartTimers();
			m_state = (gpRaceData->m_unk0x08 == 8) + 2;
			m_time = 0;
			g_unk0x5543f8.PlayMusic(1, (gpRaceData->m_unk0x10 != 5 ? -2 : 0) + 4);
			return 1;
		}
		break;
	case 2: {
		AdjustDynamicCatchup();
		sGameState* gs = gpRaceData;
		if (gs->m_unk0x08 == 5 && (FUN_inline_RaceState(0)->m_flags & 4) != 0) {
			float time = FUN_inline_RaceTime(0);
			sTableEntry* entry = gpGameData->FUN_inline_Records()->GetBestLapTime(gs->m_unk0x0c, gs->m_unk0x10);
			float best = ((float*) entry)[5];
			if (best < 0.0f || time < best) {
				sTableEntry copy;
				*(sRmName20*) copy.m_unk0x00 = *(sRmName20*) ((char*) gpGameData + 4);

				*(float*) &copy.m_unk0x00[5] = time;
				gpGameData->FUN_inline_Records()->SetBestLapTime(gpRaceData->m_unk0x0c, gpRaceData->m_unk0x10, &copy);
			}
		}

		count = 0;
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			cLegoRacer* racer = gpRaceData->FUN_inline_Racer(i);
			if (racer->m_unk0x68 == 1 || racer->m_unk0x68 == 3) {
				cCheckPointObjectInfo* state = racer->m_unk0x120;
				if (state->m_lap > state->m_laps) {
					if ((FUN_inline_Session()->m_serverState >= 7 && FUN_inline_Session()->m_serverState < 10) ||
						(FUN_inline_Session()->m_clientState >= 9 && FUN_inline_Session()->m_clientState < 12)) {
						FUN_inline_Session()->NetworkRacerFinished(*(int*) ((char*) racer + 0x5c));
					}
					else {
						g_unk0x5543f8.SetHumanInputRecorded(racer, 0);
						racer->SetRacerControl(2);
					}
				}
				else {
					count++;
				}
			}
			else if (racer->m_unk0xdc == 5) {
				count++;
			}
		}

		if (count != 0) {
			if (m_unk0x60 == 0) {
				return 1;
			}

			if (g_unk0x554470->GetButtonPressed(0xffffffff) == 0) {
				return 1;
			}

			if (g_unk0x5543f8.m_pEndCredits != 0 && g_unk0x5543f8.m_pEndCredits->m_active != 0) {
				return 1;
			}
		}

		m_state = 4;
		SetCinematicsEnabled(1);
		cInputManager* input = gpInputSystem;
		input->VTable0x00(0);
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			g_unk0x5543f8.SetHumanInputRecorded(gpRaceData->m_players[i], 0);
		}

		if (FUN_004b4a60("/savecontroldata")) {
			gpControlInterface->SaveController(0, sFileName("ControlData.dat").m_name);
		}

		if (m_unk0x60 != 0) {
			g_unk0x554470->StartMenu(tMenuPostRace);
			m_state = 8;
			m_time = g_k0x52f72c;
		}
		else {
			m_time = 0;
			m_unk0x78 = PriorToUpdatingCarUpgradeStatusDecideWhetherOrNotToPlayEndOfRaceScripts();
			m_unk0x70 = (sUnk0x554474Sub0x70*) g_unk0x554470->InformRaceHasFinished();
		}

		if (gpRaceData->m_unk0x00 == 2) {
			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				gpRaceData->FUN_inline_Racer(i)->SetRacerControl(2);
				if (FUN_inline_Session()->m_mode == 1) {
					m_state = 5;
				}
			}

			return 1;
		}

		break;
	}
	case 12: {
		cCredits* list = g_unk0x5543f8.m_pEndCredits;
		if (list != 0 && list->m_active == 0) {
			list->InitText();
			float bottom = list->m_unk0x2d4 + 1.0f;
			list->m_active = 1;
			float dy = bottom - list->m_items[0]->m_desc.m_pos.m_y;
			cTextString** item = list->m_items;
			for (i = 0; i < list->m_count; item++, i++) {
				sVec2 delta(0.0f, dy);
				(*item)->MovePosition(&delta);
				(*item)->SetVisibility(0);
			}
		}

		m_state = 0;
		return 1;
	}
	case 3: {
		AdjustDynamicCatchup();
		int done = g_unk0x554470->GetButtonPressed(0xffffffff);
		int over = FUN_inline_RaceState(0)->m_lap > FUN_inline_RaceState(0)->m_laps;
		if (m_time > 60.0f) {
			over = 1;
		}
		if (done != 0 || over != 0) {
			m_time = 0;
			m_state = 9;
			float fade = g_k0x52f738;
			g_unk0x5544a0->m_pScreenFades->ScreenFade(3, fade);
			g_unk0x5544c0->Sleep();
			return 1;
		}

		break;
	}
	case 5:
		AdjustDynamicCatchup();
		if (FUN_inline_Session()->CanEndRace() != 0) {
			m_time = 0;
			m_state = 4;
			return 1;
		}

		break;
	case 4:
		AdjustDynamicCatchup();
		if (m_time >= g_k0x52f72c) {
			if (gpRaceData->m_unk0x00 == 2 && FUN_inline_Session()->m_mode == 2) {
				m_state = 8;
				m_unk0x60 = 0;
				m_time = 0;
				return 1;
			}

			m_state = 6;
			m_unk0x60 = 0;
			m_time = 0;
			return 1;
		}

		break;
	case 6:
		AdjustDynamicCatchup();
		if (CheckHumanRacersForButtonPress(-1) != 0) {
			if (m_unk0x60 == 0) {
				AdjustDynamicDifficulty();
			}

			m_unk0x74 = 0;
			if (m_unk0x70 != 0) {
				int ilm = m_unk0x70->m_unk0x6c;
				m_unk0x74 = GetEndOfRaceScript(ilm == 1);
			}

			g_unk0x554480->ClearAllHUDs();
			if (m_unk0x74 != 0) {
				StopRacersAndWeapons();
				m_unk0x74->Activate((cLegoRacer*) gpRaceData->m_players[0], 1);
				m_state = 7;
				return 1;
			}

			g_unk0x554470->StartMenu(tMenuPostRace);
			SetCinematicsEnabled(0);
			m_state = 8;
			return 1;
		}

		break;
	case 7:
		if (m_unk0x74->IsRunning() == 0) {
			g_unk0x554480->ClearAllHUDs();
			for (i = 0; i < gpRaceData->m_numPlayers; i++) {
				cLegoRacer* racer = gpRaceData->FUN_inline_Racer(i);
				racer->FreezePlayer(1);
				racer->SetIgnoreControllerInputs(1);
			}

			if (g_unk0x554484->DoINeedToPlayTheCredits() != 0) {
				RestartRace(1);
				return 1;
			}

			g_unk0x554470->StartMenu(tMenuPostRace);
			SetCinematicsEnabled(0);
			m_state = 8;
			return 1;
		}

		break;
	case 8:
		AdjustDynamicCatchup();
		return 1;
	case 9:
		if (m_time > g_k0x52f738) {
			QuitRace(1);
		}

		break;
	}

	return 1;
}

// The colour of a credits text style, built per assignment (bytes b, g, r, a).
struct sCreditsColor {
	sCreditsColor(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_b = p_b;
		m_g = p_g;
		m_r = p_r;
		m_a = p_a;
	}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

// Credits: creates the 159 texts. The original writes one statement per text (no table): the string
// id, the style (red headings, orange sub-headings, pale blue names) and the gap to the previous
// text (0.1 for headings, none for names). The first text sits at m_unk0x2d4.
// FUNCTION: LEGORACERS2 0x40c460
void cCredits::InitText()
{
	cLegoFontManager* fontHolder = g_unk0x5544c4;
	cFont* font = fontHolder->m_pFonts[3];

	m_unk0x2d8 = sVec2(0.0f, 0.0f);
	m_unk0x2e0 = sVec2(1.0f, 1.0f);
	m_unk0x2d4 = 0.55f;

	sTextStringProps red;
	red.m_font = font;
	red.m_pos = sVec2(0.5f, 0.0f);
	red.m_color = *(unsigned int*) &sCreditsColor(0xff, 0x5a, 0x5a, 0xff);
	red.m_flags = 9;
	red.m_scale = 1.3f;
	red.m_speed = 1.0f;
	red.m_layer = 0;
	red.m_viewport = 0;

	sTextStringProps blue;
	blue.m_font = font;
	blue.m_pos = sVec2(0.5f, 0.0f);
	blue.m_color = *(unsigned int*) &sCreditsColor(0xc3, 0xc3, 0xff, 0xff);
	blue.m_flags = 9;
	blue.m_scale = 1.0f;
	blue.m_speed = 1.0f;
	blue.m_layer = 0;
	blue.m_viewport = 0;

	sTextStringProps orange;
	orange.m_font = font;
	orange.m_pos = sVec2(0.5f, 0.0f);
	orange.m_color = *(unsigned int*) &sCreditsColor(0xff, 0xa0, 0, 0xff);
	orange.m_flags = 9;
	orange.m_scale = 1.2f;
	orange.m_layer = 0;
	orange.m_viewport = 0;

	sGmTextSlot* slot = (sGmTextSlot*) &m_items[0];
	slot->FUN_0040e360(0x248, &red, m_unk0x2d4, 1);
	slot++;
	slot->FUN_0040e360(0x249, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x21d, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x24a, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x21c, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x295, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x224, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x24b, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x220, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x22c, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x223, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x21e, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x21f, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x225, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x24e, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x22d, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x24f, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x221, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x222, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x250, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x22a, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x251, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x229, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x22b, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x228, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x226, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x330, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a9, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x252, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x227, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x253, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x26e, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x293, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x254, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x331, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x255, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x26f, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x256, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x332, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25a, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x22e, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25b, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x22f, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25c, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x274, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x374, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x25d, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x275, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25e, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x276, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x373, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x257, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x271, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x258, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x272, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x259, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x273, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25f, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x267, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x27f, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b7, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3b8, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x32e, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x277, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x32f, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x27b, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x278, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x262, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x263, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x279, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x264, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x27a, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ad, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ba, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x380, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x265, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x27d, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x381, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x382, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ae, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3af, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x266, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3b9, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x27c, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x27e, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x383, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x384, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x385, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x386, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x387, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b0, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b1, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b2, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b3, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b4, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x388, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x389, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ab, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ac, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38a, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x38b, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38c, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38d, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38e, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x268, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x37e, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x280, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37f, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x341, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x376, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x281, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b5, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x342, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x343, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x344, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x345, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x346, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a6, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x269, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x377, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x282, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x378, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x283, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26a, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x379, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x284, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37a, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x285, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37b, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x286, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37c, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x287, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a0, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3a1, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26b, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x37d, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x291, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a4, &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3a5, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26c, &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x28f, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x290, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x339, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38f, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x288, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x289, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28a, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28b, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28c, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28d, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28e, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x33a, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a7, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a8, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3c0, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3c1, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3bd, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3be, &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3bf, &blue, 0.0f, 0);

	m_count = slot - (sGmTextSlot*) this;
	if (m_count > 180) {
		Fatal("Too Many Strings in credits.");
	}

	float fps = (float) (int) cAtomPhysics::PhysicsFPS;
	m_unk0x2e8 = -(((((sGmTextSlot*) &m_items[m_count - 1])->FUN_0040e430() + 0.5f)) / (fps * g_k0x52f798)); // match-only DOUBLE-PAREN: likely FADD(a, b)
}

// Creates a text: p_flag 0 puts it p_delta below the previous entry's text, otherwise p_delta below
// the description's own position.
// FUNCTION: LEGORACERS2 0x40e360
inline void sGmTextSlot::FUN_0040e360(int p_id, const sTextStringProps* p_desc, float p_delta, int p_flag)
{
	sVec2 pos = p_desc->m_pos;
	if (p_flag == 0) {
		pos.m_y = this[-1].FUN_0040e430() + p_delta;
	}
	else {
		pos.m_y += p_delta;
	}

	m_text = g_overlayManager.GetTextString(p_desc, p_id);
	FitToScreenWidth();
	m_text->FUN_004b3b10(p_id, 9, 0);
	if (m_text != 0) {
		m_text->SetVisibility(0);
		m_text->SetPosition(&pos, -1);
	}
}

// FUNCTION: LEGORACERS2 0x40e430
inline float sGmTextSlot::FUN_0040e430()
{
	if (m_text == 0) {
		return 0.0f;
	}

	return m_text->GetStringHeight() + m_text->m_desc.m_pos.m_y;
}

// FUNCTION: LEGORACERS2 0x40e450
inline void sGmTextSlot::FitToScreenWidth()
{
	if (m_text != 0) {
		float width = m_text->m_width;
		if (width > 0.9f) {
			m_text->SetScale((m_text->GetScale() / width) * 0.9f);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40e490
void cRaceManager::AdjustDynamicDifficulty()
{
	float best = 1e+11f;
	float lowSum = 0.0f;
	float highSum = 0.0f;
	int sets = 0;
	int bestPlayer = -1;
	int count = gpRaceData->m_numPlayers;
	sGamePlayerSlot* slot = gpRaceData->m_slots;
	int i;
	for (i = 0; i < count; i++, slot++) {
		cLapTimer* record = FUN_inline_RaceState(i)->m_timer;
		if (slot->m_unk0x0c == 1) {
			if (record->m_total.m_frac + record->m_total.m_sec < best) {
				// the time is read again through the new best player (rule CSE-2: the sum is evaluated twice)
				bestPlayer = i;
				best = FUN_inline_RaceState(bestPlayer)->m_timer->m_total.m_frac + FUN_inline_RaceState(bestPlayer)->m_timer->m_total.m_sec;
			}
		}
		else {
			int laps = record->m_numLaps;
			float high = 0.0f;
			float low = g_k0x52f79c;
			if (laps > 0) {
				sets++;
				for (int k = 0; k < laps; k++) {
					if (record->m_laps[k] > high) {
						high = record->m_laps[k];
					}

					if (record->m_laps[k] < low) {
						low = record->m_laps[k];
					}
				}

				lowSum = low + lowSum;
				highSum = highSum + high;
			}
		}
	}

	if (sets != 0) {
		cLapTimer* record = FUN_inline_RaceState(bestPlayer)->m_timer;
		int laps = record->m_numLaps;
		if (laps != 0) {
			float n = (float) sets;
			lowSum = lowSum / n;
			highSum = highSum / n;
			float sum = 0.0f;
			for (i = 0; i < record->m_numLaps; i++) {
				sum = sum + record->m_laps[i];
			}

			float average = sum / (float) laps;
			float change = 0.0f;
			if (average < lowSum) {
				change = g_k0x52f734;
			}
			else if (average > highSum) {
				change = -g_k0x52f734;
			}

			g_unk0x554484->m_unk0x1e28 = change + g_unk0x554484->m_unk0x1e28;
		}
	}
}

// FUNCTION: LEGORACERS2 0x40e640
void cRaceManager::AdjustDynamicCatchup()
{
	if (gpRaceData->m_unk0x24 != 0) {
		int count = gpRaceData->m_numPlayers;
		float high = -1.0f;
		float low = g_k0x52f7a8;
		int i;
		for (i = 0; i < count; i++) {
			cCheckPointObjectInfo* state = FUN_inline_RaceState(i);
			float progress = (float) state->m_lap + state->m_progress;
			if (progress > high) {
				high = progress;
			}

			if (progress < low) {
				low = progress;
			}
		}

		float mid = (low + high) * 0.5f;
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			cLegoRacer* racer = gpRaceData->FUN_inline_Racer(i);
			cCheckPointObjectInfo* state = racer->m_unk0x120;
			float diff = mid - ((float) state->m_lap + state->m_progress);
			if (diff < g_k0x52f7a4) {
				diff = g_k0x52f7a4;
			}
			else if (diff > 0.25f) {
				diff = 0.25f;
			}

			racer->m_unk0x128 = diff * 0.8f + 1.1f;
		}
	}
}

// FUNCTION: LEGORACERS2 0x40e730
void cRaceManager::EndRace(int p_flag)
{
	int i;

	cCredits* list = g_unk0x5543f8.m_pEndCredits;
	if (list != 0 && list->m_active != 0) {
		cTextString** text = list->m_items;
		int index;
		for (index = 0; index < list->m_count; text++, index++) {
			(*text)->Free();
		}

		list->m_active = 0;
		list->m_count = 0;
	}

	cRandom::GetRandomWrapper()->m_unk0x48 = 0;
	g_unk0x554480->ClearAllHUDs();
	m_unk0x64->ResetCheckPointSystem();
	m_unk0x6c->FUN_004107b0();
	if (gpRaceData->m_unk0x00 == 2) {
		gpNetworkManager->VTable0x84(0);
	}

	for (i = 0; i < gpRaceData->m_numPlayers; i++) {
		cLegoRacer* racer = gpRaceData->FUN_inline_Racer(i);
		racer->SetDefaultMode();
		gpRaceData->FUN_inline_Racer(i)->FreezePlayer(1);
	}

	m_state = 10;
	g_unk0x5544a4->DeActivateAllWeapons();
	g_unk0x55449c->InitialiseObject();
	if (p_flag != 0) {
		g_unk0x5543f8.DestroyTrack();
	}

	g_unk0x5543f8.StopMusic();
}

// FUNCTION: LEGORACERS2 0x40e830
void cRaceManager::RestartRace(int p_a)
{
	m_unk0x60 = p_a;
	EndRace(0);
	cSoundInterface::GetSoundSystem(1)->VTable0x50(2);
	m_state = g_unk0x554484->DoINeedToPlayTheCredits() != 0 ? 12 : 0;
}

// FUNCTION: LEGORACERS2 0x40e870
void cRaceManager::NextRace(int p_world, int p_race, int p_c)
{
	if (p_c != -1) {
		gpRaceData->m_unk0x14 = p_c;
	}

	if (p_world == gpRaceData->m_unk0x0c && p_race == gpRaceData->m_unk0x10) {
		RestartRace(0);
		return;
	}

	EndRace(1);
	gpRaceData->m_unk0x0c = p_world;
	gpRaceData->m_unk0x10 = p_race;
	g_unk0x554458 = p_world;
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
}

// FUNCTION: LEGORACERS2 0x40e8e0
void cRaceManager::QuitRace(int p_a)
{
	int eight = m_state == 8;
	EndRace(1);
	if (gpRaceData->m_unk0x08 == 6) {
		if (eight && p_a != 0) {
			g_unk0x554450 = 2;
			g_unk0x554454 = 0;
			return;
		}
		gpRaceData->m_unk0x08 = 7;
		int world = gpRaceData->m_unk0x0c;
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		g_unk0x554458 = world;
		return;
	}
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
}

// FUNCTION: LEGORACERS2 0x40e970
void cRaceManager::QuitRaceToBonus(int p_bonus)
{
	EndRace(1);
	gpRaceData->m_unk0x10 = p_bonus + 1;
	gpRaceData->m_unk0x08 = 4;
	int world = gpRaceData->m_unk0x0c;
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
	g_unk0x554458 = world;
}

// FUNCTION: LEGORACERS2 0x40e9c0
cEventList* cRaceManager::GetEndOfRaceScript(int p_won)
{
	if (gpRaceData->m_unk0x08 == 6) {
		if (gpRaceData->m_unk0x0c == 0 || gpRaceData->m_unk0x10 == 5) {
			if (m_unk0x78 != 0) {
				return cEventList::GetEventList(p_won ? "boss_win" : "boss_lose");
			}
		}
		else if (p_won != 0) {
			return cEventList::GetEventList("standard_win");
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x40ea20
int cRaceManager::PriorToUpdatingCarUpgradeStatusDecideWhetherOrNotToPlayEndOfRaceScripts()
{
	sGameState* gs = gpRaceData;
	cStoryManager* save = g_unk0x554484;
	if (gs->m_unk0x04 != 0) {
		if (gs->m_unk0x0c == 0) {
			return save->m_unlocks.HasGoldenBrickRace(0, gs->m_unk0x10) == 0;
		}

		if (gs->m_unk0x10 == 5) {
			if (save->HasBossBeenDefeated(gs->m_unk0x0c) != 0 && gpRaceData->m_unk0x0c != 4) {
				return 0;
			}
		}
	}

	return 1;
}


// FUNCTION: LEGORACERS2 0x40ea80
void cRaceManager::StopRacersAndWeapons()
{
	g_unk0x5544a4->DeActivateAllWeapons();
	for (int i = 0; i < gpRaceData->m_numPlayers; i++) {
		cLegoRacer* racer = gpRaceData->FUN_inline_Racer(i);
		racer->RepairRacer();
		racer->FreezePlayer(1);
		racer->SetPosition(&Vector(0, 0, 0), 1);
	}
}

// FUNCTION: LEGORACERS2 0x40eb00
void cRaceManager::SetCinematicsEnabled(int p_enabled)
{
	int on = p_enabled != 0;
	cCinematicDirector* cine = cCinematicDirector::Instance();
	cine->SetViewportState(0, on);
	if (gpRaceData->m_unk0x00 == 1) {
		cine->SetViewportState(1, on);
	}
}

// FUNCTION: LEGORACERS2 0x40eb40
void cRaceManager::LoadSoundsThatNeedLoadingLastCosOfThePoxyPCSoundEngineGrrrrrrr()
{
	m_unk0x6c->m_lights->LoadStartSounds();
}

// FUNCTION: LEGORACERS2 0x40eb50
void cRaceManager::RemoveSoundsThatNeedLoadingLastCosOfThePoxyPCSoundEngineGrrrrrrr()
{
	m_unk0x6c->m_lights->RemoveStartSounds();
}

// PS2 cRaceManager::CheckHumanRacersForButtonPress: the same body as cBattleManager's, so the link shares it.
// FUNCTION: LEGORACERS2 0x406810 FOLDED
int cRaceManager::CheckHumanRacersForButtonPress(int p_mask)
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
