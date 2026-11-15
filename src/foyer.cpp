#include "foyer.h"

#include "controller.h"
#include "foyerhotspot.h"
#include "cutscene.h"
#include "startlights.h"
#include "gameview.h" // cUnk0x5544a0

inline void cUnk0x55447c::FUN_inline_SetMode(int p_mode, float p_time)
{
	((cUnk0x478bc0*) g_unk0x5544a0->m_unk0x58)->FUN_00478dd0(p_mode, p_time);
}
#include "unk679e34.h"
#include "window.h"

#include <stdio.h>
#include <string.h>

// The foyer target is the cutscene target (cutscene.h), which forwards to the AI object.
inline void cFoyerTarget::FUN_004496a0(int p_a) { ((cCutsceneTarget*) this)->FUN_004496a0(p_a); }

// Static initialisers: 0x43a0e0 (2 pi, from maths.h), 0x43a100 (g_noname), 0x43a120 - 0x43a1b0
// (float globals), 0x43a1e0 (the factory) and 0x43b1d0 (g_zeroVec). The matching jmp thunks
// (0x43a0d0 ...) are compiler generated.

// Unit-local constants (.rdata 0x530c60 - 0x530c78; 0x530c64 / 0x530c68 hold 2.2374 and 3.6, used
// by the state machine 0x43a480, which is not decompiled).
// GLOBAL: LEGORACERS2 0x530c6c
const float c_unk0x530c6c = 0.25f;

// GLOBAL: LEGORACERS2 0x530c70
const float c_unk0x530c70 = 0.8f;

// GLOBAL: LEGORACERS2 0x530c74
const float c_unk0x530c74 = 0.25f;

// GLOBAL: LEGORACERS2 0x530c78
const float c_unk0x530c78 = 0.7f;

// GLOBAL: LEGORACERS2 0x541c08
const float c_unk0x541c08 = 0.5f;

// Names for the jump point script paths (0x43aec0) and the characters (0x43b1f0), in .rdata.
// GLOBAL: LEGORACERS2 0x530c7c
const char* const g_unk0x530c7c[8] = {"intro3_workman2pos", "default_workman2pos", "intro3_postmanpos",
									  "default_postmanpos", "intro3_firemanpos", "default_firemanpos",
									  "intro3_policemanpos", "default_policemanpos"};

// Which character is where, by foyer state: (position name index, challenge visible) pairs.
// GLOBAL: LEGORACERS2 0x530c9c
const int g_unk0x530c9c[8][8] = {{0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 0, 1, 0, 1, 0}, {2, 1, 0, 0, 0, 0, 0, 0},
								 {2, 1, 2, 1, 0, 0, 0, 0}, {2, 1, 2, 1, 2, 1, 0, 0}, {2, 1, 2, 1, 2, 1, 2, 1},
								 {2, 1, 2, 1, 2, 1, 2, 1}, {2, 1, 2, 1, 2, 1, 2, 1}};

// GLOBAL: LEGORACERS2 0x541c0c
const char* const g_unk0x541c0c[5] = {"jump short", "jump full", "go away", "no jump", "defeat bosses"};

// GLOBAL: LEGORACERS2 0x541c20
const char* const g_unk0x541c20[5] = {"sandy", "arctic", "dino", "lom", "cc"};

// GLOBAL: LEGORACERS2 0x541c34
const char* const g_unk0x541c34[5] = {"sandy island", "arctic", "adventurers", "mars", "carcraze"};

// GLOBAL: LEGORACERS2 0x541c48
const char* const g_unk0x541c48[4] = {"workmanchallenge", "postmanchallenge", "firemanchallenge",
									  "policemanchallenge"};

// GLOBAL: LEGORACERS2 0x541c58
const char* const g_unk0x541c58[4] = {"workman2", "postman", "fireman", "policeman"};

// 0x56cbb8: this unit's g_noname (gamestatics.h).

// GLOBAL: LEGORACERS2 0x56cb7c
float g_unk0x56cb7c = 1.0f / c_unk0x541c08;

// GLOBAL: LEGORACERS2 0x56cbb0
float g_unk0x56cbb0 = 1.0f / c_unk0x530c6c;

// GLOBAL: LEGORACERS2 0x56cbac
float g_unk0x56cbac = c_unk0x530c70 * 3.0f - c_unk0x530c70;

// GLOBAL: LEGORACERS2 0x56cb78
float g_unk0x56cb78 = 1.0f / c_unk0x530c74;

// GLOBAL: LEGORACERS2 0x56cb90
cFoyerStartPosFactory g_foyerStartPosFactory("cFoyerStartPos");

// FUNCTION: LEGORACERS2 0x43a200
cObject* cFoyerStartPosFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cFoyerStartPos(p_desc);
}

// FUNCTION: LEGORACERS2 0x43a2a0
int cFoyerStartPos::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x43a2b0
void cFoyerStartPos::FUN_004a2f10()
{
	if (g_unk0x55447c) {
		g_unk0x55447c->FUN_0043a440(this);
	}

	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x43a2d0
void cFoyerStartPos::FUN_004a2fe0()
{
	if (g_unk0x55447c) {
		g_unk0x55447c->FUN_0043a460(this);
	}

	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x43a2f0
cUnk0x55447c::cUnk0x55447c(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_state(9), m_nextState(9), m_unk0x60(-1), m_unk0x64(0), m_hasPos(0),
	  m_unk0xe0(-1), m_unk0xe4(0), m_unk0xe8(0), m_unk0x150(0), m_unk0x154(-1)
{
	int i;
	for (i = 0; i < 13; i++) {
		m_hotSpots[i] = 0;
	}

	for (i = 0; i < 13; i++) {
		m_startPos[i] = 0;
	}

	cCutscene** jump = &m_jumps[0][0];
	for (i = 0; i < 25; i++) {
		jump[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43a3b0
cUnk0x55447c::~cUnk0x55447c()
{
}

// FUNCTION: LEGORACERS2 0x43a3c0
void cUnk0x55447c::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x43a3d0
void cUnk0x55447c::FUN_0043a3d0()
{
	m_state = 0;
	m_unk0xe4 = m_unk0xe8;
	m_unk0xe8 = 0;
	FUN_inline_SetMode(2, c_unk0x530c78);
}

// FUNCTION: LEGORACERS2 0x43a410
void cUnk0x55447c::FUN_0043a410(cFoyerHotSpot* p_spot)
{
	m_hotSpots[p_spot->m_index] = p_spot;
}

// FUNCTION: LEGORACERS2 0x43a420
void cUnk0x55447c::FUN_0043a420(cFoyerHotSpot* p_spot)
{
	m_hotSpots[p_spot->m_index] = 0;
}

// FUNCTION: LEGORACERS2 0x43a440
void cUnk0x55447c::FUN_0043a440(cFoyerStartPos* p_pos)
{
	int slot = p_pos->m_slot;
	if (slot >= 0 && slot < 13) {
		m_startPos[slot] = p_pos;
	}
}

// FUNCTION: LEGORACERS2 0x43a460
void cUnk0x55447c::FUN_0043a460(cFoyerStartPos* p_pos)
{
	int slot = p_pos->m_slot;
	if (slot >= 0 && slot < 13) {
		m_startPos[slot] = 0;
	}
}

// 0x43a480 (1402 bytes) is the state machine, slot 6 of the vtable.
// STUB: LEGORACERS2 0x43a480
int cUnk0x55447c::VTable0x18(float p_time)
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x43aa60
void cUnk0x55447c::FUN_0043aa60()
{
	g_unk0x5543f8.FUN_0040a3b0();
	g_unk0x549e80->VTable0x00(0);
	m_unk0x64->FUN_004496a0(1);
	g_unk0x554480->FUN_00433090();
	g_unk0x5543f8.FUN_00409880();
	m_state = 9;
}

// FUNCTION: LEGORACERS2 0x43aab0
void cUnk0x55447c::FUN_0043aab0()
{
	FUN_0043ab70(8);
}

// FUNCTION: LEGORACERS2 0x43aac0
void cUnk0x55447c::FUN_0043aac0(int p_a)
{
	m_state = 5;
	m_unk0xe0 = p_a;
	g_unk0x554484->m_unk0x1df0 = g_unk0x53e3c0->m_unk0x0c + 8;
}

// FUNCTION: LEGORACERS2 0x43aaf0
void cUnk0x55447c::FUN_0043aaf0(int p_a)
{
	g_unk0x53e3c0->m_unk0x10 = p_a;
	if (g_unk0x53e3c0->m_unk0x0c) {
		FUN_0043ab70(4);
		g_unk0x554484->m_unk0x1df0 = p_a - 1;
	} else {
		m_state = 4;
		g_unk0x554484->m_unk0x1df0 = p_a - 1;
	}
}

// FUNCTION: LEGORACERS2 0x43ab40
void cUnk0x55447c::FUN_0043ab40(int p_a, int p_b)
{
	g_unk0x53e3c0->m_unk0x10 = p_a + 1;
	FUN_0043ab70(6);
	g_unk0x554484->m_unk0x1df0 = p_b + 5;
}

// FUNCTION: LEGORACERS2 0x43ab70
void cUnk0x55447c::FUN_0043ab70(int p_a)
{
	m_state = 3;
	m_nextState = p_a;
	FUN_inline_SetMode(3, c_unk0x530c78);
}

// FUNCTION: LEGORACERS2 0x43aba0
void cUnk0x55447c::FUN_0043aba0(int p_a)
{
	for (int i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		m_unk0x64->FUN_004496a0(p_a);
	}

	FUN_0043ac30(p_a == 0);
}

// FUNCTION: LEGORACERS2 0x43abf0
int cUnk0x55447c::FUN_0043abf0(sVec3* p_out)
{
	if (!m_hasPos) {
		return 0;
	}

	*p_out = m_pos;
	return 1;
}

// FUNCTION: LEGORACERS2 0x43ac30
void cUnk0x55447c::FUN_0043ac30(int p_a)
{
	int other;
	if (g_unk0x53e3c0->m_unk0x04 != 0 && m_unk0xe4 == 0) {
		if (p_a != 0) {
			m_hasPos = 1;
			g_unk0x554484->FUN_00411d40(&p_a, &other);
			if (p_a != -1) {
				FUN_0043acb0(p_a);
				return;
			}

			if (other != -1) {
				FUN_0043ad10(other);
				return;
			}
		}

		m_hasPos = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43acb0
void cUnk0x55447c::FUN_0043acb0(int p_i)
{
	if (p_i >= 0 && p_i <= 6) {
		cPosObject* object = (cPosObject*) FUN_004a37f0(&g_progressScriptNames[p_i], 1, 0);
		if (object) {
			m_pos = object->m_pos;
			m_hasPos = 1;
		} else {
			m_hasPos = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x43ad10
void cUnk0x55447c::FUN_0043ad10(int p_i)
{
	cFoyerHotSpot* spot = m_hotSpots[p_i];
	if (spot) {
		m_pos = spot->m_pos;
		m_hasPos = 1;
	} else {
		m_hasPos = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43ad60
void cUnk0x55447c::FUN_0043ad60(int p_a)
{
	int count = p_a ? 1 : 5;
	sFileName name;
	cCutscene** row = &m_jumps[0][0];
	for (int i = 0; i < count; i++, row += 5) {
		if (i != p_a) {
			int n = 1;
			if (p_a == 0) {
				n = 5;
				if (i != 4) {
					n = 4;
				}
			}

			cCutscene** entry = row;
			for (int j = 0; j < n; j++, entry++) {
				FUN_0043aec0(&name, p_a, i, j);
				*entry = FUN_0047f820(name.m_name);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x43ae20
void cUnk0x55447c::FUN_0043ae20(int p_a)
{
	sFileName name;
	int i = p_a ? 0 : 4;
	cCutscene** row = &m_jumps[i][4];
	for (; i >= 0; i--, row -= 5) {
		if (i != p_a) {
			cCutscene** entry = row;
			for (int j = 4; j >= 0; j--, entry--) {
				if (*entry) {
					FUN_0043aec0(&name, p_a, i, j);
					FUN_0047f910(name.m_name);
					*entry = 0;
				}
			}
		}
	}
}

// Builds the path of the jump point script for a world, area and jump kind.
// FUNCTION: LEGORACERS2 0x43aec0
void cUnk0x55447c::FUN_0043aec0(sFileName* p_out, int p_a, int p_b, int p_c)
{
	char levelName[0x40];
	if (FUN_004b4a60("/levelname")) {
		FUN_004b4a80("/levelname", levelName, 0x40);
		if (strcmp(levelName, "geoff#\\default world") == 0) {
			sprintf(p_out->m_name, "Game Data\\scripts\\%s\\Default Jump Point\\%s %s.txt", g_unk0x541c34[p_a],
					g_unk0x541c20[p_b], g_unk0x541c0c[p_c]);
			return;
		}
	}

	sprintf(p_out->m_name, "Game Data\\scripts\\%s\\Jump Point\\%s %s.txt", g_unk0x541c34[p_a], g_unk0x541c20[p_b],
			g_unk0x541c0c[p_c]);
}

// FUNCTION: LEGORACERS2 0x43afb0
void cUnk0x55447c::FUN_0043afb0(int p_i)
{
	if (p_i != -1) {
		m_unk0x150 = (cCutscene*) FUN_0047f990(g_progressScriptNames[p_i].m_name);
		if (m_unk0x150) {
			m_unk0x154 = p_i;
			m_state = 2;
			FUN_0043ac30(0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43b000
void cUnk0x55447c::FUN_0043b000(int p_i)
{
	int j = g_unk0x554484->FUN_00411cb0(p_i);
	cCutscene* cutscene = *(cCutscene**) ((char*) this + 0xd0 + (j + p_i * 5) * 4);
	if (cutscene) {
		if (!cutscene->FUN_004801c0()) {
			cutscene->FUN_0047fa00((cCutsceneTarget*) m_unk0x64, 1);
			m_unk0x154 = j;
			m_unk0x150 = cutscene;
			m_state = 2;
			FUN_0043ac30(0);
			m_unk0x60 = p_i + 8;
		}
	}
}

static inline void FUN_inline_Changed(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (!(flags & 8)) {
		flags |= 0x2000000;
	}
}

static inline void FUN_inline_Show(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if ((flags & 8) != 8) {
		flags |= 8;
		FUN_inline_Changed(p_object);
	}
}

static inline void FUN_inline_Hide(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (flags & 8) {
		flags &= ~8;
		FUN_inline_Changed(p_object);
	}
}

// FUNCTION: LEGORACERS2 0x43b070
void cUnk0x55447c::FUN_0043b070()
{
	if (g_unk0x53e3c0->m_unk0x0c != 0 && m_unk0xe4 == 0) {
		cSaveGame* save = g_unk0x554484;
		cObject* barrier = FUN_004a37f0(&sName24("boss_barrier"), 0, 0);
		cObject* barrier2 = FUN_004a37f0(&sName24("boss_barrier2"), 0, 0);
		if (save->m_raceBits.FUN_0040b0f0(g_unk0x53e3c0->m_unk0x0c, 5)) {
			if (barrier) {
				FUN_inline_Show(barrier);
				FUN_004b9830((cUnk0x4d7eb0*) barrier->m_unk0x54->m_unk0x08);
			}

			if (barrier2) {
				FUN_inline_Hide(barrier2);
				FUN_004b9850(barrier2->m_unk0x54->m_unk0x08);
			}
		} else {
			if (barrier2) {
				FUN_inline_Show(barrier2);
				FUN_004b9830((cUnk0x4d7eb0*) barrier2->m_unk0x54->m_unk0x08);
			}

			if (barrier) {
				FUN_inline_Hide(barrier);
				FUN_004b9850(barrier->m_unk0x54->m_unk0x08);
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x56cb80
sFoyerVec3Zero g_unk0x56cb80;

// FUNCTION: LEGORACERS2 0x43b1f0
void cUnk0x55447c::FUN_0043b1f0(int p_a)
{
	const int* entry = g_unk0x530c9c[p_a];
	int offset = 0;
	int index = 0;
	do {
		cFoyerNode* character = (cFoyerNode*) FUN_004a37f0(
			&sName24(*(const char* const*) ((const char*) g_unk0x541c58 + offset)), 1, 0);
		cObject* challenge = FUN_004a37f0(
			&sName24(*(const char* const*) ((const char*) g_unk0x541c48 + offset)), 1, 0);
		if (entry[0] != 0) {
			// The name table starts one entry after c_unk0x530c78 (g_unk0x530c7c); the entry is never 0 here.
			sName24 name(((const char* const*) &c_unk0x530c78)[entry[0] + index]);
			cPosRotObject* spot = (cPosRotObject*) FUN_004a37f0(&name, 1, 0);
			character->m_inner.VTable0x20(&spot->m_pos);
			character->m_inner.VTable0x24(&spot->m_rot);
		} else {
			character->m_inner.VTable0x20(&g_unk0x56cb80);
		}

		unsigned int hidden = entry[1] == 0;
		if (((challenge->m_flags >> 2) & 1) != hidden) {
			challenge->m_flags = (hidden << 2) | (challenge->m_flags & ~4);
		}

		offset += 4;
		index += 2;
		entry += 2;
	} while (offset < 0x10);

	if (p_a == 1) {
		if (g_unk0x554484->m_raceBits.FUN_0040b140(0)) {
			cFoyerNode* node = (cFoyerNode*) ((cCutscene*) FUN_0047f990("intro"))->FUN_004801a0(1);
			cPosRotObject* spot = (cPosRotObject*) FUN_004a37f0(&sName24("intro2_sparkypos"), 1, 0);
			node->m_inner.VTable0x20(&spot->m_pos);
			node->m_inner.VTable0x24(&spot->m_rot);
		}
	}
}
