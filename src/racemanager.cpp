#include "speedconv.h"
#include "racestart.h"
#include "gamestatics.h"
#include "racemanager.h"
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

// The players of the race (gpRaceData + 0x28) are the AI / driver objects (aisupervisor.h).
inline cLegoRacer* FUN_inline_Racer(int p_index)
{
	return (cLegoRacer*) gpRaceData->m_players[p_index];
}

inline sRaceCarState* FUN_inline_RaceState(int p_index)
{
	return (sRaceCarState*) FUN_inline_Racer(p_index)->m_unk0x120;
}

// The best race time of car p_index.
inline float FUN_inline_RaceTime(int p_index)
{
	float t = FUN_inline_RaceState(p_index)->m_unk0x40->m_unk0x6c;
	return t;
}

// The description cStartOfRace is created from: the object description head and nothing
// more, but a type of its own that is built from a head (the PS2 build names it sInitStartOfRace
// and the constructor takes a pointer to one). Being a separate object copied from the head
// temporary is what gives 0x40ba40 its second 0x34-byte stack slot. It belongs with
// cStartOfRace in startlights.h; it is kept here so that header's symbol count stays put.
struct sStartLightsManagerDesc : public sObjectDescHeader {
	sStartLightsManagerDesc(const sObjectDescHeader& p_head) : sObjectDescHeader(p_head) {}
};

// FUNCTION: LEGORACERS2 0x40b9c0
cRaceManager::cRaceManager(sObjectDescHeader* p_desc)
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
	sStartLightsManagerDesc desc(sObjectDescHeader(2, String24("Start of Race Manager"), String24(g_unk0x553888)));
	m_unk0x6c = new cStartOfRace((sObjectDesc*) &desc);
	m_unk0x6c->InitialiseObject();
	unsigned int& flags = m_unk0x6c->m_flags;
	flags |= 0x400000;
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
		g_unk0x5544a0->m_unk0x58->ScreenFade(2, fade);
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
		((cPS2SoundInterface*) &g_unk0x67a090)->FUN_004ef550(mode);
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
			g_unk0x5543f8.SetHumanInputRecorded((cGmPlayerObj*) gpRaceData->m_players[i], m_unk0x60 == 0);
			FUN_inline_Racer(i)->SetIgnoreControllerInputs(0);
		}

		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			if (FUN_inline_Racer(i)->m_unk0x68 == 1) {
				g_unk0x554480->GetHUDForRacer((cHudCar*) gpRaceData->m_players[i]);
			}
		}

		FUN_004af2f0(1)->VTable0x2c(0);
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
			cLegoRacer* racer = FUN_inline_Racer(i);
			if (racer->m_unk0x68 == 1 || racer->m_unk0x68 == 3) {
				sRaceCarState* state = (sRaceCarState*) racer->m_unk0x120;
				if (state->m_lap > state->m_laps) {
					if ((FUN_inline_Session()->m_serverState >= 7 && FUN_inline_Session()->m_serverState < 10) ||
						(FUN_inline_Session()->m_clientState >= 9 && FUN_inline_Session()->m_clientState < 12)) {
						FUN_inline_Session()->NetworkRacerFinished(*(int*) ((char*) racer + 0x5c));
					}
					else {
						g_unk0x5543f8.SetHumanInputRecorded((cGmPlayerObj*) racer, 0);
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

			if (g_unk0x5543f8.m_unk0xd8 != 0 && g_unk0x5543f8.m_unk0xd8->m_active != 0) {
				return 1;
			}
		}

		m_state = 4;
		SetCinematicsEnabled(1);
		cControllerInputManager* input = gpInputSystem;
		input->VTable0x00(0);
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			g_unk0x5543f8.SetHumanInputRecorded((cGmPlayerObj*) gpRaceData->m_players[i], 0);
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
				FUN_inline_Racer(i)->SetRacerControl(2);
				if (FUN_inline_Session()->m_mode == 1) {
					m_state = 5;
				}
			}

			return 1;
		}

		break;
	}
	case 12: {
		cCredits* list = g_unk0x5543f8.m_unk0xd8;
		if (list != 0 && list->m_active == 0) {
			list->InitText();
			float bottom = list->m_unk0x2d4 + 1.0f;
			list->m_active = 1;
			float dy = bottom - list->m_items[0]->m_desc.m_y;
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
			g_unk0x5544a0->m_unk0x58->ScreenFade(3, fade);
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
		if (((cBattleManager*) this)->CheckHumanRacersForButtonPress(-1) != 0) { // 0x406810 ignores its this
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
				m_unk0x74->Activate((cCutsceneTarget*) gpRaceData->m_players[0], 1);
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
				cLegoRacer* racer = FUN_inline_Racer(i);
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

// The text description as the credits code writes it (layout of sOverlayTextDesc; the position is one
// vector, which the original assigns from a vector temporary).
// match-only (HEADER origin, cr7): this file-local view and the casts at the call statements below stand in
// for the shared sOverlayTextDesc. Using sOverlayTextDesc as overlay.h has it today scores 95.52 (its
// constructor stores the clip rectangle last, this view first, and keeps the position as two floats):
// the header lane should check that constructor's order. The old `blueP` pointer local (inline budget
// steering at the tail) is gone (cr7 crack, 100 -> 99.65).
// SIZE 0x34
struct sCreditsTextDesc {
	sCreditsTextDesc() : m_font(0), m_color(0xffffffff)
	{
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
		m_flags = 0;
		m_layer = 0;
		m_scale = 1.0f;
		m_speed = 0;
		m_viewport = 0;
	}

	struct cFont* m_font;  // 0x00
	unsigned int m_color;  // 0x04
	sVec2 m_pos;           // 0x08
	sVec2 m_clip[2];       // 0x10
	unsigned int m_flags;  // 0x20
	int m_layer;           // 0x24
	float m_scale;         // 0x28
	float m_speed;         // 0x2c
	int m_viewport;        // 0x30
};

// Credits: creates the 159 texts. The original writes one statement per text (no table): the string
// id, the style (red headings, orange sub-headings, pale blue names) and the gap to the previous
// text (0.1 for headings, none for names). The first text sits at m_unk0x2d4.
// FUNCTION: LEGORACERS2 0x40c460
void cCredits::InitText()
{
	sHudFontHolder* fontHolder = g_unk0x5544c4;
	cFont* font = (cFont*) fontHolder->m_unk0x0c;

	m_unk0x2d8 = sVec2(0.0f, 0.0f);
	m_unk0x2e0 = sVec2(1.0f, 1.0f);
	m_unk0x2d4 = 0.55f;

	sCreditsTextDesc red;
	red.m_font = font;
	red.m_pos = sVec2(0.5f, 0.0f);
	red.m_color = *(unsigned int*) &sCreditsColor(0xff, 0x5a, 0x5a, 0xff);
	red.m_flags = 9;
	red.m_scale = 1.3f;
	red.m_speed = 1.0f;
	red.m_layer = 0;
	red.m_viewport = 0;

	sCreditsTextDesc blue;
	blue.m_font = font;
	blue.m_pos = sVec2(0.5f, 0.0f);
	blue.m_color = *(unsigned int*) &sCreditsColor(0xc3, 0xc3, 0xff, 0xff);
	blue.m_flags = 9;
	blue.m_scale = 1.0f;
	blue.m_speed = 1.0f;
	blue.m_layer = 0;
	blue.m_viewport = 0;

	sCreditsTextDesc orange;
	orange.m_font = font;
	orange.m_pos = sVec2(0.5f, 0.0f);
	orange.m_color = *(unsigned int*) &sCreditsColor(0xff, 0xa0, 0, 0xff);
	orange.m_flags = 9;
	orange.m_scale = 1.2f;
	orange.m_layer = 0;
	orange.m_viewport = 0;

	sGmTextSlot* slot = (sGmTextSlot*) &m_items[0];
	slot->FUN_0040e360(0x248, (sOverlayTextDesc*) &red, m_unk0x2d4, 1);
	slot++;
	slot->FUN_0040e360(0x249, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x21d, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x24a, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x21c, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x295, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x224, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x24b, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x220, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x22c, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x223, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x21e, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x21f, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x225, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x24e, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x22d, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x24f, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x221, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x222, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x250, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x22a, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x251, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x229, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x22b, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x228, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x226, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x330, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a9, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x252, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x227, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x253, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x26e, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x293, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x254, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x331, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x255, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x26f, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x256, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x332, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25a, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x22e, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25b, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x22f, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25c, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x274, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x374, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x25d, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x275, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25e, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x276, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x373, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x257, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x271, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x258, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x272, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x259, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x273, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x25f, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x267, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x27f, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b7, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3b8, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x32e, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x277, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x32f, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x27b, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x278, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x262, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x263, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x279, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x264, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x27a, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ad, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ba, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x380, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x265, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x27d, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x381, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x382, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ae, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3af, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x266, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3b9, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x27c, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x27e, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x383, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x384, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x385, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x386, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x387, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b0, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b1, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b2, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b3, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b4, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x388, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x389, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ab, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ac, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38a, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x38b, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38c, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38d, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38e, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x268, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x37e, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x280, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37f, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x341, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x376, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x281, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b5, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x342, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x343, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x344, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x345, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x346, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a6, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x269, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x377, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x282, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x378, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x283, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26a, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x379, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x284, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37a, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x285, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37b, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x286, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37c, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x287, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a0, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3a1, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26b, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x37d, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x291, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a4, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3a5, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26c, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x28f, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x290, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x339, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38f, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x288, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x289, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28a, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28b, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28c, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28d, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28e, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x33a, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a7, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a8, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3c0, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3c1, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3bd, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3be, (sOverlayTextDesc*) &blue, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3bf, (sOverlayTextDesc*) &blue, 0.0f, 0);

	m_count = slot - (sGmTextSlot*) this;
	if (m_count > 180) {
		Fatal("Too Many Strings in credits.");
	}

	float fps = (float) (int) g_unk0x579140;
	m_unk0x2e8 = -(((((sGmTextSlot*) &m_items[m_count - 1])->FUN_0040e430() + 0.5f)) / (fps * g_k0x52f798)); // match-only DOUBLE-PAREN: likely FADD(a, b)
}

// Creates a text: p_flag 0 puts it p_delta below the previous entry's text, otherwise p_delta below
// the description's own position.
// FUNCTION: LEGORACERS2 0x40e360
inline void sGmTextSlot::FUN_0040e360(int p_id, const sOverlayTextDesc* p_desc, float p_delta, int p_flag)
{
	sVec2 pos = *(const sVec2*) &p_desc->m_x;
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

	return m_text->GetStringHeight() + m_text->m_desc.m_y;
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
		sRaceLapRecord* record = FUN_inline_RaceState(i)->m_unk0x40;
		if (slot->m_unk0x0c == 1) {
			if (record->m_unk0x60 + record->m_unk0x5c < best) {
				// the time is read again through the new best player (rule CSE-2: the sum is evaluated twice)
				bestPlayer = i;
				best = FUN_inline_RaceState(bestPlayer)->m_unk0x40->m_unk0x60 + FUN_inline_RaceState(bestPlayer)->m_unk0x40->m_unk0x5c;
			}
		}
		else {
			int laps = record->m_unk0x78;
			float high = 0.0f;
			float low = g_k0x52f79c;
			if (laps > 0) {
				sets++;
				for (int k = 0; k < laps; k++) {
					if (record->m_unk0x7c[k] > high) {
						high = record->m_unk0x7c[k];
					}

					if (record->m_unk0x7c[k] < low) {
						low = record->m_unk0x7c[k];
					}
				}

				lowSum = low + lowSum;
				highSum = highSum + high;
			}
		}
	}

	if (sets != 0) {
		sRaceLapRecord* record = FUN_inline_RaceState(bestPlayer)->m_unk0x40;
		int laps = record->m_unk0x78;
		if (laps != 0) {
			float n = (float) sets;
			lowSum = lowSum / n;
			highSum = highSum / n;
			float sum = 0.0f;
			for (i = 0; i < record->m_unk0x78; i++) {
				sum = sum + record->m_unk0x7c[i];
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
			sRaceCarState* state = FUN_inline_RaceState(i);
			float progress = (float) state->m_lap + state->m_unk0x34;
			if (progress > high) {
				high = progress;
			}

			if (progress < low) {
				low = progress;
			}
		}

		float mid = (low + high) * 0.5f;
		for (i = 0; i < gpRaceData->m_numPlayers; i++) {
			cLegoRacer* racer = FUN_inline_Racer(i);
			sRaceCarState* state = (sRaceCarState*) racer->m_unk0x120;
			float diff = mid - ((float) state->m_lap + state->m_unk0x34);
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

	cCredits* list = g_unk0x5543f8.m_unk0xd8;
	if (list != 0 && list->m_active != 0) {
		cTextString** text = list->m_items;
		int index;
		for (index = 0; index < list->m_count; text++, index++) {
			(*text)->Free();
		}

		list->m_active = 0;
		list->m_count = 0;
	}

	GetRandomWrapper()->m_unk0x48 = 0;
	g_unk0x554480->ClearAllHUDs();
	m_unk0x64->ResetCheckPointSystem();
	m_unk0x6c->FUN_004107b0();
	if (gpRaceData->m_unk0x00 == 2) {
		gpNetworkManager->VTable0x84(0);
	}

	for (i = 0; i < gpRaceData->m_numPlayers; i++) {
		cLegoRacer* racer = FUN_inline_Racer(i);
		racer->SetDefaultMode();
		FUN_inline_Racer(i)->FreezePlayer(1);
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
	FUN_004af2f0(1)->VTable0x50(2);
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
				return FUN_0047f990(p_won ? "boss_win" : "boss_lose");
			}
		}
		else if (p_won != 0) {
			return FUN_0047f990("standard_win");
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
		cLegoRacer* racer = FUN_inline_Racer(i);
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
