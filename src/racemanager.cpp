#include "racemanager.h"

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

// GLOBAL: LEGORACERS2 0x52f724
const float g_k0x52f724 = 0.8f;
// GLOBAL: LEGORACERS2 0x55e190
const float g_unk0x55e190 = g_k0x52f724 * 3.0f - g_k0x52f724;

// GLOBAL: LEGORACERS2 0x52f728
const float g_k0x52f728 = 0.25f;
// GLOBAL: LEGORACERS2 0x55e188
const float g_unk0x55e188 = 1.0f / g_k0x52f728;

// GLOBAL: LEGORACERS2 0x55e1a0
sName24 g_unk0x55e1a0 = sName24("noname");

// GLOBAL: LEGORACERS2 0x52f72c
const float g_k0x52f72c = 5.0f;

// GLOBAL: LEGORACERS2 0x53e958
const float g_k0x53e958 = 0.5f;
// GLOBAL: LEGORACERS2 0x55e18c
const float g_unk0x55e18c = 1.0f / g_k0x53e958;

// GLOBAL: LEGORACERS2 0x52f730
const float g_k0x52f730 = 0.25f;
// GLOBAL: LEGORACERS2 0x55e194
const float g_unk0x55e194 = 1.0f / g_k0x52f730;

// GLOBAL: LEGORACERS2 0x52f734
const float g_k0x52f734 = 0.03f;
// GLOBAL: LEGORACERS2 0x52f738
const float g_k0x52f738 = 3.0f;
// GLOBAL: LEGORACERS2 0x52f73c
const float g_k0x52f73c = 1.0f;

// The vtable of sUnk0x554474 (0x52f740) comes between these two groups of constants.

const float g_k0x52f794 = 60.0f;
// GLOBAL: LEGORACERS2 0x52f798
const float g_k0x52f798 = 120.0f;
// GLOBAL: LEGORACERS2 0x52f79c
const float g_k0x52f79c = 1e+11f;
const float g_k0x52f7a0 = 1.1f;
// GLOBAL: LEGORACERS2 0x52f7a4
const float g_k0x52f7a4 = -0.25f;
// GLOBAL: LEGORACERS2 0x52f7a8
const float g_k0x52f7a8 = 99999.9f;

extern cUnk0x67a090 g_unk0x67a090;

// The players of the race (g_unk0x53e3c0 + 0x28) are the AI / driver objects (aisupervisor.h).
inline cAIObject* FUN_inline_Racer(int p_index)
{
	return (cAIObject*) g_unk0x53e3c0->m_players[p_index];
}

inline sRaceCarState* FUN_inline_RaceState(int p_index)
{
	return (sRaceCarState*) FUN_inline_Racer(p_index)->m_unk0x120;
}

inline cStartLightsManager* FUN_inline_NewStartLightsManager(sObjectDescHeader p_desc)
{
	return new cStartLightsManager((sObjectDesc*) &p_desc);
}

// FUNCTION: LEGORACERS2 0x40b9c0
sUnk0x554474::sUnk0x554474(sObjectDescHeader* p_desc)
	: cObject(9, (sObjectDesc*) p_desc, 0), m_time(0), m_unk0x60(0), m_unk0x64(0), m_unk0x6c(0), m_state(10)
{
}

// SYNTHETIC: LEGORACERS2 0x40ba10
// sUnk0x554474::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x40ba30
sUnk0x554474::~sUnk0x554474()
{
}

// FUNCTION: LEGORACERS2 0x40ba40
void sUnk0x554474::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_unk0x6c = FUN_inline_NewStartLightsManager(sObjectDescHeader(2, sName24("Start of Race Manager"), sName24(g_unk0x553888)));
	m_unk0x6c->FUN_004a2f10();
	unsigned int& flags = m_unk0x6c->m_flags;
	flags |= 0x400000;
}

// FUNCTION: LEGORACERS2 0x40baf0
void sUnk0x554474::FUN_004a2fe0()
{
	if (m_unk0x6c) {
		m_unk0x6c->FUN_004a2fe0();
		if (m_unk0x6c) {
			delete m_unk0x6c;
		}

		m_unk0x6c = 0;
	}

	cObject::FUN_004a2fe0();
}

// The first five dwords of a record (the name).
struct sRmName20 {
	int m_v[5];
};

// FUNCTION: LEGORACERS2 0x40bb20
int sUnk0x554474::VTable0x18(float p_time)
{
	int i;
	int count;

	float now = p_time + m_time;
	m_time = now;

	switch (m_state) {
	case 0: {
		g_unk0x5544a0->m_unk0x58->FUN_00478dd0(2, g_k0x52f73c);
		sGameState* gs = g_unk0x53e3c0;
		int kind = gs->m_unk0x08;
		m_unk0x64->m_laps = gs->m_unk0x14;
		m_unk0x64->m_loop = kind == 5;
		m_unk0x70 = 0;
		((cSoundManager*) &g_unk0x67a090)->FUN_004ef550((m_unk0x60 != 0) + 1);
		if (FUN_004b4a60("/loadcontroldata")) {
			g_unk0x54a330->FUN_004b9190(0, sFileName("ControlData.dat").m_name);
			m_unk0x60 = 1;
		}

		if (m_unk0x60 == 0 && g_unk0x53e3c0->m_unk0x08 == 6) {
			g_unk0x554484->FUN_00411110();
		}

		int v = m_unk0x60;
		FUN_inline_GetFrameTimer()->FUN_004a3810(v);
		g_unk0x5543f8.FUN_004086e0();
		if (m_unk0x60 == 0 && g_unk0x53e3c0->m_unk0x08 != 8) {
			FUN_0040eb00(0);
		}
		else {
			FUN_0040eb00(1);
		}

		if (g_unk0x53e3c0->m_unk0x00 == 2) {
			g_unk0x549fbc->VTable0x84(1);
		}

		for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
			g_unk0x5543f8.FUN_0040a150((cGmPlayerObj*) g_unk0x53e3c0->m_players[i], m_unk0x60 == 0);
			FUN_inline_Racer(i)->FUN_0044a550(0);
		}

		for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
			if (FUN_inline_Racer(i)->m_unk0x68 == 1) {
				g_unk0x554480->FUN_00433050((cHudCar*) g_unk0x53e3c0->m_players[i]);
			}
		}

		FUN_004af2f0(1)->VTable0x2c(0);
		g_unk0x5543f8.FUN_0040a290(1, (g_unk0x53e3c0->m_unk0x10 != 5 ? -2 : 0) + 3);
		m_unk0x6c->m_state = 0;
		m_unk0x6c->m_time = 0;
		m_state = 1;
		m_time = 0;
		m_unk0x64->FUN_004bc700();
		v = m_unk0x60;
		FUN_inline_GetFrameTimer()->FUN_004a3810(v);
		return 1;
	}
	case 1:
		if (m_unk0x6c->m_state == 5) {
			if (m_unk0x60 == 0 && g_unk0x53e3c0->m_unk0x08 != 8) {
				g_unk0x549e80->VTable0x00(1);
			}

			m_unk0x64->FUN_004bc700();
			m_unk0x64->FUN_004bc760();
			m_time = 0;
			m_state = (g_unk0x53e3c0->m_unk0x08 == 8) + 2;
			g_unk0x5543f8.FUN_0040a290(1, (g_unk0x53e3c0->m_unk0x10 != 5 ? -2 : 0) + 4);
			return 1;
		}
		break;
	case 2: {
		FUN_0040e640();
		sGameState* gs = g_unk0x53e3c0;
		if (gs->m_unk0x08 == 5 && (FUN_inline_RaceState(0)->m_flags & 4) != 0) {
			float time = FUN_inline_RaceState(0)->m_unk0x40->m_unk0x6c;
			sTableEntry* entry = g_unk0x53e3bc->FUN_inline_Records()->FUN_0040afc0(gs->m_unk0x0c, gs->m_unk0x10);
			float best = ((float*) entry)[5];
			if (best < 0.0f || time < best) {
				sTableEntry copy;
				*(sRmName20*) copy.m_unk0x00 = *(sRmName20*) ((char*) g_unk0x53e3bc + 4);

				*(float*) &copy.m_unk0x00[5] = time;
				g_unk0x53e3bc->FUN_inline_Records()->FUN_0040af60(g_unk0x53e3c0->m_unk0x0c, g_unk0x53e3c0->m_unk0x10, &copy);
			}
		}

		count = 0;
		for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
			cAIObject* racer = FUN_inline_Racer(i);
			if (racer->m_unk0x68 == 1 || racer->m_unk0x68 == 3) {
				sRaceCarState* state = (sRaceCarState*) racer->m_unk0x120;
				if (state->m_lap > state->m_laps) {
					if ((FUN_inline_Session()->m_serverState >= 7 && FUN_inline_Session()->m_serverState < 10) ||
						(FUN_inline_Session()->m_clientState >= 9 && FUN_inline_Session()->m_clientState < 12)) {
						FUN_inline_Session()->FUN_00494d10(*(int*) ((char*) racer + 0x5c));
					}
					else {
						g_unk0x5543f8.FUN_0040a150((cGmPlayerObj*) racer, 0);
						racer->FUN_00449640(2);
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

		if (g_unk0x53e3c0->m_numPlayers > 0) {
			if (count != 0) {
				if (m_unk0x60 == 0) {
					return 1;
				}

				if (g_unk0x554470->FUN_00429060(0xffffffff) == 0) {
					return 1;
				}

				if (g_unk0x5543f8.m_unk0xd8 != 0 && g_unk0x5543f8.m_unk0xd8->m_active != 0) {
					return 1;
				}
			}
		}

		m_state = 4;
		FUN_0040eb00(1);
		g_unk0x549e80->VTable0x00(0);
		for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
			g_unk0x5543f8.FUN_0040a150((cGmPlayerObj*) g_unk0x53e3c0->m_players[i], 0);
		}

		if (FUN_004b4a60("/savecontroldata")) {
			g_unk0x54a330->FUN_004b90b0(0, sFileName("ControlData.dat").m_name);
		}

		if (m_unk0x60 != 0) {
			g_unk0x554470->FUN_00427d90(0x29);
			m_state = 8;
			m_time = g_k0x52f72c;
		}
		else {
			m_time = 0;
			m_unk0x78 = FUN_0040ea20();
			m_unk0x70 = (sUnk0x554474Sub0x70*) g_unk0x554470->FUN_0042a7e0();
		}

		if (g_unk0x53e3c0->m_unk0x00 == 2 && g_unk0x53e3c0->m_numPlayers > 0) {
			for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
				FUN_inline_Racer(i)->FUN_00449640(2);
				if (FUN_inline_Session()->m_mode == 1) {
					m_state = 5;
				}
			}

			return 1;
		}

		break;
	}
	case 12: {
		sGmTextList* list = g_unk0x5543f8.m_unk0xd8;
		if (list != 0 && list->m_active == 0) {
			list->FUN_0040c460();
			float bottom = list->m_unk0x2d4 + 1.0f;
			list->m_active = 1;
			float dy = bottom - list->m_items[0]->m_desc.m_y;
			for (i = 0; i < list->m_count; i++) {
				sVec2 delta(0.0f, dy);
				list->m_items[i]->FUN_004b3dc0(&delta);
				list->m_items[i]->FUN_004b3950(0);
			}
		}

		m_state = 0;
		return 1;
	}
	case 3: {
		FUN_0040e640();
		int done = g_unk0x554470->FUN_00429060(0xffffffff);
		int over = FUN_inline_RaceState(0)->m_lap > FUN_inline_RaceState(0)->m_laps;
		if (m_time > 60.0f) {
			over = 1;
		}
		if (done != 0 || over != 0) {
			m_time = 0;
			m_state = 9;
			g_unk0x5544a0->m_unk0x58->FUN_00478dd0(3, g_k0x52f738);
			g_unk0x5544c0->FUN_00406d60();
			return 1;
		}

		break;
	}
	case 5:
		FUN_0040e640();
		if (FUN_inline_Session()->FUN_00494d80() != 0) {
			m_time = 0;
			m_state = 4;
			return 1;
		}

		break;
	case 4:
		FUN_0040e640();
		if (m_time >= g_k0x52f72c) {
			if (g_unk0x53e3c0->m_unk0x00 == 2 && FUN_inline_Session()->m_mode == 2) {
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
		FUN_0040e640();
		if (((cBattleManager*) this)->FUN_00406810(-1) != 0) { // 0x406810 ignores its this
			if (m_unk0x60 == 0) {
				FUN_0040e490();
			}

			m_unk0x74 = 0;
			if (m_unk0x70 != 0) {
				m_unk0x74 = FUN_0040e9c0(m_unk0x70->m_unk0x6c == 1);
			}

			g_unk0x554480->FUN_00433090();
			if (m_unk0x74 != 0) {
				FUN_0040ea80();
				m_unk0x74->FUN_0047fa00((cCutsceneTarget*) g_unk0x53e3c0->m_players[0], 1);
				m_state = 7;
				return 1;
			}

			g_unk0x554470->FUN_00427d90(0x29);
			FUN_0040eb00(0);
			m_state = 8;
			return 1;
		}

		break;
	case 7:
		if (m_unk0x74->FUN_004801c0() == 0) {
			g_unk0x554480->FUN_00433090();
			for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
				FUN_inline_Racer(i)->FUN_004496a0(1);
				FUN_inline_Racer(i)->FUN_0044a550(1);
			}

			if (g_unk0x554484->FUN_004117a0() != 0) {
				FUN_0040e830(1);
				return 1;
			}

			g_unk0x554470->FUN_00427d90(0x29);
			FUN_0040eb00(0);
			m_state = 8;
			return 1;
		}

		break;
	case 8:
		FUN_0040e640();
		return 1;
	case 9:
		if (now > g_k0x52f738) {
			FUN_0040e8e0(1);
		}

		break;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x40c460
void sGmTextList::FUN_0040c460()
{
	sHudFontHolder* fontHolder = g_unk0x5544c4;
	sFont* font = (sFont*) fontHolder->m_unk0x0c;

	m_unk0x2d8 = 0;
	m_unk0x2dc = 0.0f;
	m_unk0x2e0 = 1.0f;
	m_unk0x2e4 = 1.0f;
	m_unk0x2d4 = 0.55f;

	// The three text styles: A (red, 1.3), B (orange, 1.2) and C (pale blue, 1.0).
	sOverlayTextDesc descs[3];
	descs[0].m_font = font;
	descs[0].m_color = 0xffff5a5a;
	descs[0].m_x = 0.5f;
	descs[0].m_y = 0.0f;
	descs[0].m_flags = 9;
	descs[0].m_layer = 0;
	descs[0].m_scale = 1.3f;
	descs[0].m_speed = 1.0f;
	descs[0].m_viewport = 0;
	descs[1].m_font = font;
	descs[1].m_color = 0xffffa000;
	descs[1].m_x = 0.5f;
	descs[1].m_y = 0.0f;
	descs[1].m_flags = 9;
	descs[1].m_layer = 0;
	descs[1].m_scale = 1.2f;
	descs[1].m_speed = 0.0f;
	descs[1].m_viewport = 0;
	descs[2].m_font = font;
	descs[2].m_color = 0xffc3c3ff;
	descs[2].m_x = 0.5f;
	descs[2].m_y = 0.0f;
	descs[2].m_flags = 9;
	descs[2].m_layer = 0;
	descs[2].m_scale = 1.0f;
	descs[2].m_speed = 1.0f;
	descs[2].m_viewport = 0;

	// The texts in order: the string id and the style (0 A, 1 B, 2 C). A and B texts are put 0.1
	// below the previous text, C texts directly below.
	static const struct {
		int m_id;
		int m_style;
	} items[159] = {
	{0x248,0},{0x249,1},{0x21d,2},{0x24a,1},{0x21c,2},{0x295,1},{0x224,2},{0x24b,1},{0x220,2},{0x22c,2},
	{0x223,2},{0x21e,2},{0x21f,2},{0x225,2},{0x24e,1},{0x22d,2},{0x24f,1},{0x221,2},{0x222,2},{0x250,1},
	{0x22a,2},{0x251,1},{0x229,2},{0x22b,2},{0x228,2},{0x226,2},{0x330,2},{0x3a9,2},{0x252,1},{0x227,2},
	{0x253,1},{0x26e,2},{0x293,2},{0x254,1},{0x331,2},{0x255,1},{0x26f,2},{0x256,1},{0x332,2},{0x25a,1},
	{0x22e,2},{0x25b,1},{0x22f,2},{0x25c,1},{0x274,2},{0x374,0},{0x25d,1},{0x275,2},{0x25e,1},{0x276,2},
	{0x373,0},{0x257,1},{0x271,2},{0x258,1},{0x272,2},{0x259,1},{0x273,2},{0x25f,0},{0x267,1},{0x27f,2},
	{0x3b7,1},{0x3b8,2},{0x32e,1},{0x277,2},{0x32f,1},{0x27b,2},{0x278,2},{0x262,0},{0x263,1},{0x279,2},
	{0x264,1},{0x27a,2},{0x3ad,2},{0x3ba,1},{0x380,2},{0x265,1},{0x27d,2},{0x381,2},{0x382,2},{0x3ae,2},
	{0x3af,2},{0x266,1},{0x3b9,2},{0x27c,2},{0x27e,2},{0x383,2},{0x384,2},{0x385,2},{0x386,2},{0x387,2},
	{0x3b0,2},{0x3b1,2},{0x3b2,2},{0x3b3,2},{0x3b4,2},{0x388,1},{0x389,2},{0x3ab,2},{0x3ac,2},{0x38a,1},
	{0x38b,2},{0x38c,2},{0x38d,2},{0x38e,2},{0x268,0},{0x37e,1},{0x280,2},{0x37f,1},{0x341,2},{0x376,1},
	{0x281,2},{0x3b5,2},{0x342,1},{0x343,2},{0x344,2},{0x345,2},{0x346,2},{0x3a6,2},{0x269,0},{0x377,1},
	{0x282,2},{0x378,1},{0x283,2},{0x26a,0},{0x379,1},{0x284,2},{0x37a,1},{0x285,2},{0x37b,1},{0x286,2},
	{0x37c,1},{0x287,2},{0x3a0,1},{0x3a1,2},{0x26b,0},{0x37d,1},{0x291,2},{0x3a4,1},{0x3a5,2},{0x26c,0},
	{0x28f,2},{0x290,2},{0x339,2},{0x38f,2},{0x288,2},{0x289,2},{0x28a,2},{0x28b,2},{0x28c,2},{0x28d,2},
	{0x28e,2},{0x33a,2},{0x3a7,2},{0x3a8,2},{0x3c0,2},{0x3c1,2},{0x3bd,2},{0x3be,2},{0x3bf,2},
	};

	sGmTextSlot* slot = (sGmTextSlot*) &m_items[0];

	// The first text sits at m_unk0x2d4.
	sVec2 pos(descs[0].m_x, m_unk0x2d4 + descs[0].m_y);
	slot->m_text = g_overlayManager.FUN_004b3470(&descs[0], items[0].m_id);
	slot->FUN_0040e450();
	slot->m_text->FUN_004b3b10(items[0].m_id, 9, 0);
	if (slot->m_text != 0) {
		slot->m_text->FUN_004b3950(0);
		slot->m_text->FUN_004b3d40(&pos, -1);
	}

	int i;
	for (i = 1; i < 159; i++) {
		slot++;
		int style = items[i].m_style;
		slot->FUN_0040e360(items[i].m_id, &descs[style], style != 2 ? 0.1f : 0.0f, 0);
	}

	m_count = ((char*) slot - (char*) this) >> 2;
	if (m_count > 180) {
		FUN_004ab2a0("Too Many Strings in credits.");
	}

	float fps = (float) (int) g_unk0x579140;
	m_unk0x2e8 = -((((sGmTextSlot*) &m_items[m_count - 1])->FUN_0040e430() + 0.5f) / (fps * g_k0x52f798));
}

// FUNCTION: LEGORACERS2 0x40e360
void sGmTextSlot::FUN_0040e360(int p_id, const sOverlayTextDesc* p_desc, float p_delta, int p_flag)
{
	sVec2 pos = *(const sVec2*) &p_desc->m_x;
	float y;
	if (p_flag == 0) {
		if (((sGmTextSlot*) this)[-1].m_text == 0) {
			y = 0.0f;
		}
		else {
			y = ((sGmTextSlot*) this)[-1].m_text->FUN_004b3ec0() + ((sGmTextSlot*) this)[-1].m_text->m_desc.m_y;
		}
	}
	else {
		y = pos.m_y;
	}

	pos.m_y = y + p_delta;
	m_text = g_overlayManager.FUN_004b3470(p_desc, p_id);
	if (m_text != 0) {
		// match-only: the original keeps the width in the (dead) p_delta slot
		p_delta = m_text->m_width;
		if (p_delta > 0.9f) {
			m_text->FUN_004b3e50((m_text->FUN_004b3ea0() / p_delta) * 0.9f);
		}
	}

	m_text->FUN_004b3b10(p_id, 9, 0);
	if (m_text != 0) {
		m_text->FUN_004b3950(0);
		m_text->FUN_004b3d40(&pos, -1);
	}
}

// FUNCTION: LEGORACERS2 0x40e430
float sGmTextSlot::FUN_0040e430()
{
	if (m_text == 0) {
		return 0.0f;
	}

	return m_text->FUN_004b3ec0() + m_text->m_desc.m_y;
}

// FUNCTION: LEGORACERS2 0x40e450
void sGmTextSlot::FUN_0040e450()
{
	if (m_text != 0) {
		float width = m_text->m_width;
		if (width > 0.9f) {
			m_text->FUN_004b3e50((m_text->FUN_004b3ea0() / width) * 0.9f);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40e490
void sUnk0x554474::FUN_0040e490()
{
	int i = 0;
	float best = 1e+11f;
	int sets = 0;
	int bestPlayer = -1;
	sGameState* gs = g_unk0x53e3c0;
	if (0 < gs->m_numPlayers) {
		float lowSum = 0.0f;
		float highSum = 0.0f;
		do {
			sRaceLapRecord* record = FUN_inline_RaceState(i)->m_unk0x40;
			if (gs->m_slots[i].m_unk0x0c == 1) {
				if (record->m_unk0x60 + record->m_unk0x5c < best) {
					best = record->m_unk0x60 + record->m_unk0x5c;
					bestPlayer = i;
				}
			}
			else {
				int laps = record->m_unk0x78;
				float high = 0.0f;
				if (0 < laps) {
					sets++;
					float low = g_k0x52f79c;
					if (0 < laps) {
						float* time = record->m_unk0x7c;
						do {
							if (high < *time) {
								high = *time;
							}

							if (*time < low) {
								low = *time;
							}

							time++;
							laps--;
						} while (laps != 0);
					}

					lowSum = low + lowSum;
					highSum = highSum + high;
				}
			}

			i++;
		} while (i < g_unk0x53e3c0->m_numPlayers);

		if (sets != 0) {
			sRaceLapRecord* record = FUN_inline_RaceState(bestPlayer)->m_unk0x40;
			int laps = record->m_unk0x78;
			if (laps != 0) {
				float sum = 0.0f;
				if (0 < laps) {
					float* time = record->m_unk0x7c;
					int n = laps;
					do {
						sum = sum + *time;
						time++;
						n--;
					} while (n != 0);
				}

				float change;
				if (lowSum / (float) sets <= sum / (float) laps) {
					change = 0.0f;
					if (highSum / (float) sets < sum / (float) laps) {
						change = -g_k0x52f734;
					}
				}
				else {
					change = g_k0x52f734;
				}

				g_unk0x554484->m_unk0x1e28 = change + g_unk0x554484->m_unk0x1e28;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x40e640
void sUnk0x554474::FUN_0040e640()
{
	if (g_unk0x53e3c0->m_unk0x24 != 0) {
		int count = g_unk0x53e3c0->m_numPlayers;
		float high = -1.0f;
		float low = g_k0x52f7a8;
		int i;
		if (0 < count) {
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
		}

		high = (low + high) * 0.5f;
		if (0 < count) {
			for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
				cAIObject* racer = FUN_inline_Racer(i);
				sRaceCarState* state = (sRaceCarState*) racer->m_unk0x120;
				float diff = high - ((float) state->m_lap + state->m_unk0x34);
				if (diff < g_k0x52f7a4) {
					diff = g_k0x52f7a4;
				}
				else if (diff > 0.25f) {
					diff = 0.25f;
				}

				*(float*) ((char*) racer + 0x128) = diff * 0.8f + 1.1f;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x40e730
void sUnk0x554474::FUN_0040e730(int p_flag)
{
	int i;

	sGmTextList* list = g_unk0x5543f8.m_unk0xd8;
	if (list != 0 && list->m_active != 0) {
		cOverlayText** p = list->m_items;
		int k;
		for (k = 0; k < list->m_count; k++, p++) {
			(*p)->FUN_004b3920();
		}

		list->m_active = 0;
		list->m_count = 0;
	}

	FUN_004b99b0()->m_unk0x48 = 0;
	g_unk0x554480->FUN_00433090();
	m_unk0x64->FUN_004bc160();
	m_unk0x6c->FUN_004107b0();
	if (g_unk0x53e3c0->m_unk0x00 == 2) {
		g_unk0x549fbc->VTable0x84(0);
	}

	for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		cAIObject* racer = FUN_inline_Racer(i);
		racer->VTable0x70();
		FUN_inline_Racer(i)->FUN_004496a0(1);
	}

	m_state = 10;
	g_unk0x5544a4->FUN_004907f0();
	g_unk0x55449c->FUN_004a2f10();
	if (p_flag != 0) {
		g_unk0x5543f8.FUN_00409e50();
	}

	g_unk0x5543f8.FUN_0040a3b0();
}

// FUNCTION: LEGORACERS2 0x40e830
void sUnk0x554474::FUN_0040e830(int p_a)
{
	m_unk0x60 = p_a;
	FUN_0040e730(0);
	FUN_004af2f0(1)->VTable0x50(2);
	m_state = g_unk0x554484->FUN_004117a0() != 0 ? 12 : 0;
}

// FUNCTION: LEGORACERS2 0x40e870
void sUnk0x554474::FUN_0040e870(int p_a, int p_b, int p_c)
{
	if (p_c != -1) {
		g_unk0x53e3c0->m_unk0x14 = p_c;
	}

	if (p_a == g_unk0x53e3c0->m_unk0x0c && p_b == g_unk0x53e3c0->m_unk0x10) {
		FUN_0040e830(0);
		return;
	}

	FUN_0040e730(1);
	g_unk0x53e3c0->m_unk0x0c = p_a;
	g_unk0x53e3c0->m_unk0x10 = p_b;
	g_unk0x554458 = p_a;
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
}

// FUNCTION: LEGORACERS2 0x40e8e0
void sUnk0x554474::FUN_0040e8e0(int p_a)
{
	int eight = m_state == 8;
	FUN_0040e730(1);
	if (g_unk0x53e3c0->m_unk0x08 == 6) {
		if (eight && p_a != 0) {
			g_unk0x554450 = 2;
			g_unk0x554454 = 0;
			return;
		}
		g_unk0x53e3c0->m_unk0x08 = 7;
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		g_unk0x554458 = g_unk0x53e3c0->m_unk0x0c;
		return;
	}
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
}

// FUNCTION: LEGORACERS2 0x40e970
void sUnk0x554474::FUN_0040e970(int p_a)
{
	FUN_0040e730(1);
	g_unk0x53e3c0->m_unk0x10 = p_a + 1;
	g_unk0x53e3c0->m_unk0x08 = 4;
	int v = g_unk0x53e3c0->m_unk0x0c;
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
	g_unk0x554458 = v;
}

// FUNCTION: LEGORACERS2 0x40e9c0
cCutscene* sUnk0x554474::FUN_0040e9c0(int p_won)
{
	if (g_unk0x53e3c0->m_unk0x08 == 6) {
		if (g_unk0x53e3c0->m_unk0x0c == 0 || g_unk0x53e3c0->m_unk0x10 == 5) {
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
int sUnk0x554474::FUN_0040ea20()
{
	sGameState* gs = g_unk0x53e3c0;
	cSaveGame* save = g_unk0x554484;
	if (gs->m_unk0x04 != 0) {
		if (gs->m_unk0x0c == 0) {
			return save->m_unlocks.FUN_00410d70(0, gs->m_unk0x10) == 0;
		}

		if (gs->m_unk0x10 == 5) {
			if (save->FUN_00411c80(gs->m_unk0x0c) != 0 && g_unk0x53e3c0->m_unk0x0c != 4) {
				return 0;
			}
		}
	}

	return 1;
}

// An sVec3 temporary built in an argument list (the original passes &sVec3(0, 0, 0)).
struct sVec3Temp : public sVec3 {
	sVec3Temp(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// FUNCTION: LEGORACERS2 0x40ea80
void sUnk0x554474::FUN_0040ea80()
{
	g_unk0x5544a4->FUN_004907f0();
	for (int i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		cAIObject* racer = FUN_inline_Racer(i);
		racer->VTable0x64();
		racer->FUN_004496a0(1);
		racer->VTable0x5c(&sVec3Temp(0, 0, 0), 1);
	}
}

// FUNCTION: LEGORACERS2 0x40eb00
void sUnk0x554474::FUN_0040eb00(int p_a)
{
	int on = p_a != 0;
	cCinematicManager* cine = cCinematicManager::FUN_0045ba20();
	cine->FUN_0045bc10(0, on);
	if (g_unk0x53e3c0->m_unk0x00 == 1) {
		cine->FUN_0045bc10(1, on);
	}
}

// FUNCTION: LEGORACERS2 0x40eb40
void sUnk0x554474::FUN_0040eb40()
{
	m_unk0x6c->m_lights->FUN_0040f7e0();
}

// FUNCTION: LEGORACERS2 0x40eb50
void sUnk0x554474::FUN_0040eb50()
{
	m_unk0x6c->m_lights->FUN_0040fb70();
}
