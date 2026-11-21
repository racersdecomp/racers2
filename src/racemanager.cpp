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
// External linkage: slizerdisk.cpp's angle table reads this constant. A plain namespace-scope const is
// file-local in C++, so that reference used to resolve to a zero autostub (eq1: 0x48be10 stored 0).
extern const float g_k0x52f7a4;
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

// The description cStartLightsManager is created from: the object description head and nothing
// more, but a type of its own that is built from a head (the PS2 build names it sInitStartOfRace
// and the constructor takes a pointer to one). Being a separate object copied from the head
// temporary is what gives 0x40ba40 its second 0x34-byte stack slot. It belongs with
// cStartLightsManager in startlights.h; it is kept here so that header's symbol count stays put.
struct sStartLightsManagerDesc : public sObjectDescHeader {
	sStartLightsManagerDesc(const sObjectDescHeader& p_head) : sObjectDescHeader(p_head) {}
};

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
	sStartLightsManagerDesc desc(sObjectDescHeader(2, sName24("Start of Race Manager"), sName24(g_unk0x553888)));
	m_unk0x6c = new cStartLightsManager((sObjectDesc*) &desc);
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
		float fade = g_k0x52f73c;
		g_unk0x5544a0->m_unk0x58->FUN_00478dd0(2, fade);
		sGameState* gs = g_unk0x53e3c0;
		cCheckPointSupervisor* cps = m_unk0x64;
		int kind = gs->m_unk0x08;
		cps->m_laps = gs->m_unk0x14;
		cps->m_loop = kind == 5;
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
		FUN_0040eb00(m_unk0x60 != 0 || g_unk0x53e3c0->m_unk0x08 == 8);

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
		cStartLightsManager* lights = m_unk0x6c;
		lights->m_state = 0;
		lights->m_time = 0;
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
			m_state = (g_unk0x53e3c0->m_unk0x08 == 8) + 2;
			m_time = 0;
			g_unk0x5543f8.FUN_0040a290(1, (g_unk0x53e3c0->m_unk0x10 != 5 ? -2 : 0) + 4);
			return 1;
		}
		break;
	case 2: {
		FUN_0040e640();
		sGameState* gs = g_unk0x53e3c0;
		if (gs->m_unk0x08 == 5 && (FUN_inline_RaceState(0)->m_flags & 4) != 0) {
			float time = FUN_inline_RaceState(0)->m_unk0x40->m_unk0x6c;
			sGameSettings* st = g_unk0x53e3bc;
			sTableEntry* entry = st->FUN_inline_Records()->FUN_0040afc0(gs->m_unk0x0c, gs->m_unk0x10);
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

		if (g_unk0x53e3c0->m_unk0x00 == 2) {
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
			cOverlayText** item = list->m_items;
			for (i = 0; i < list->m_count; item++, i++) {
				sVec2 delta(0.0f, dy);
				(*item)->FUN_004b3dc0(&delta);
				(*item)->FUN_004b3950(0);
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
			float fade = g_k0x52f738;
			g_unk0x5544a0->m_unk0x58->FUN_00478dd0(3, fade);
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
				cAIObject* racer = FUN_inline_Racer(i);
				racer->FUN_004496a0(1);
				racer->FUN_0044a550(1);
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
// match-only: the pointer casts at the call statements below. Each cast to the unrelated type adds
// one unit to the caller's size, which moves the inline budget cut from 42 to the original's 43
// expanded FUN_0040e360 sites (the remaining 116 are calls). The last 48 blue sites pass the
// `blueP` pointer local instead (~1.7 IL less each, budget -2x): the remaining budget at the tail
// then drops below FUN_0040e430's size (inlprobe: 128..139 -> ~55 IL) and the tail CALLS it, as the
// original does (window 40..64 such sites; 80 loses the 43rd expansion). Original spelling unknown.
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

	struct sFont* m_font;  // 0x00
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
void sGmTextList::FUN_0040c460()
{
	sHudFontHolder* fontHolder = g_unk0x5544c4;
	sFont* font = (sFont*) fontHolder->m_unk0x0c;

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

	const sOverlayTextDesc* blueP = (const sOverlayTextDesc*) &blue; // match-only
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
	slot->FUN_0040e360(0x3b1, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b2, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b3, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b4, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x388, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x389, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ab, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3ac, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38a, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x38b, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38c, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38d, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38e, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x268, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x37e, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x280, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37f, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x341, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x376, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x281, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3b5, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x342, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x343, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x344, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x345, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x346, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a6, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x269, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x377, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x282, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x378, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x283, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26a, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x379, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x284, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37a, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x285, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37b, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x286, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x37c, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x287, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a0, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3a1, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26b, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x37d, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x291, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a4, (sOverlayTextDesc*) &orange, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x3a5, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x26c, (sOverlayTextDesc*) &red, 0.1f, 0);
	slot++;
	slot->FUN_0040e360(0x28f, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x290, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x339, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x38f, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x288, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x289, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28a, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28b, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28c, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28d, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x28e, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x33a, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a7, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3a8, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3c0, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3c1, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3bd, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3be, blueP, 0.0f, 0);
	slot++;
	slot->FUN_0040e360(0x3bf, blueP, 0.0f, 0);

	m_count = slot - (sGmTextSlot*) this;
	if (m_count > 180) {
		FUN_004ab2a0("Too Many Strings in credits.");
	}

	float fps = (float) (int) g_unk0x579140;
	m_unk0x2e8 = -((((sGmTextSlot*) &m_items[m_count - 1])->FUN_0040e430() + 0.5f) / (fps * g_k0x52f798));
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

	m_text = g_overlayManager.FUN_004b3470(p_desc, p_id);
	FUN_0040e450();
	m_text->FUN_004b3b10(p_id, 9, 0);
	if (m_text != 0) {
		m_text->FUN_004b3950(0);
		m_text->FUN_004b3d40(&pos, -1);
	}
}

// FUNCTION: LEGORACERS2 0x40e430
inline float sGmTextSlot::FUN_0040e430()
{
	if (m_text == 0) {
		return 0.0f;
	}

	return m_text->FUN_004b3ec0() + m_text->m_desc.m_y;
}

// FUNCTION: LEGORACERS2 0x40e450
inline void sGmTextSlot::FUN_0040e450()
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
	float lowSum = 0.0f;
	float highSum = 0.0f;
	float best = 1e+11f;
	int sets = 0;
	int bestPlayer = -1;
	int count = g_unk0x53e3c0->m_numPlayers;
	int i;
	for (i = 0; i < count; i++) {
		sRaceLapRecord* record = FUN_inline_RaceState(i)->m_unk0x40;
		if (g_unk0x53e3c0->m_slots[i].m_unk0x0c == 1) {
			if (record->m_unk0x60 + record->m_unk0x5c < best) {
				best = record->m_unk0x60 + record->m_unk0x5c;
				bestPlayer = i;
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
			float* times = record->m_unk0x7c;
			for (i = 0; i < laps; i++) {
				sum = sum + times[i];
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
		for (k = 0; k < list->m_count; p++, k++) {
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
		int v = g_unk0x53e3c0->m_unk0x0c;
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		g_unk0x554458 = v;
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
