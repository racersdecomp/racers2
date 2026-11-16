#include "cinematicmanager.h"

#include "maths.h"
#include "terrain.h"
#include "random.h"
#include "aisupervisor.h"
#include "cineslot.h"

// Unit 0x45c230 - 0x45c490. Static initialisers in order: 2 pi (0x45c230/0x45c240), g_unk0x56f998
// (0x45c250/0x45c260), g_unk0x56f990 (0x45c280/0x45c290), g_unk0x56f9a8 (0x45c2b0/0x45c2c0),
// g_unk0x56f994 (0x45c2d0/0x45c2e0), g_unk0x56f99c (0x45c300/0x45c310). The destructor at 0x45c340
// (stores the abstract base's vtable 0x5324a0, deletes if bit 0 is set) is shared by both classes'
// vtables; the base class has pure virtuals in slots 1 to 5.

const float g_unk0x0800 = 0.8f;
const float g_unk0x0250 = 0.25f;
const float g_unk0x0251 = 0.25f;

// GLOBAL: LEGORACERS2 0x56f998
float g_unk0x56f998 = g_unk0x0800 * 3.0f - g_unk0x0800;

// GLOBAL: LEGORACERS2 0x56f990
float g_unk0x56f990 = 1.0f / g_unk0x0250;

// GLOBAL: LEGORACERS2 0x56f9a8
sName24 g_unk0x56f9a8 = sName24("noname");

// GLOBAL: LEGORACERS2 0x56f994
float g_unk0x56f994 = 1.0f / 0.5f;

// GLOBAL: LEGORACERS2 0x56f99c
float g_unk0x56f99c = 1.0f / g_unk0x0251;

// FUNCTION: LEGORACERS2 0x45c330
cCineController::cCineController()
{
}

// FUNCTION: LEGORACERS2 0x45c360
int cCineController::VTable0x0c()
{
	return g_unk0x53e3c0->m_unk0x00 == 1 ? 2 : 1;
}

// FUNCTION: LEGORACERS2 0x45c370
int cCineController::VTable0x10(int p_slot)
{
	return g_unk0x5544dc[p_slot];
}

// Fill p_entries with one candidate shot per player: the player's car is the followed object, the
// priority comes from the AI object (at least 8 for the player the slot belongs to).
// FUNCTION: LEGORACERS2 0x45c380
int cCineController::VTable0x14(int p_slot, int p_count, void* p_entries)
{
	int cmp2_d0 = 0; // match-only: dead locals shift the RNG imul operand tie (unfixable_audit 2)
	int cmp2_d1 = 1; // match-only
	int cmp2_d2 = 2; // match-only
	cRandomFloat* rnd = &FUN_004b99b0()->m_float1;
	unsigned int seed = rnd->m_seed * rnd->m_mul + rnd->m_add;
	unsigned int bits = (rnd->m_mask & seed) | *(unsigned int*) &rnd->m_scale;
	rnd->m_seed = seed;
	float extra = (*(float*) &bits - 1.0f) * 3.0f;
	if (g_unk0x53e3c0->m_count <= 0) {
		return g_unk0x53e3c0->m_count;
	}

	sCineEntry* entry = (sCineEntry*) p_entries;
	for (int i = 0; i < g_unk0x53e3c0->m_count; i++, entry++) {
		cAIObject* player = (cAIObject*) g_unk0x53e3c0->m_players[i];
		*entry = g_unk0x56fa28;
		int priority = player->FUN_0044a870();
		if (p_slot == *(int*) ((char*) player + 0x58) && priority < 8) {
			priority = 8;
		}
		char* object = *(char**) ((char*) player + 0x1e8);
		entry->m_unk0x34 = object ? (cCineTarget*) (object + 0x58) : 0;
		entry->m_unk0x04 = priority;
		entry->m_unk0x58 = 7.5f;
		if (priority == 9) {
			entry->m_unk0x54 = 1.5f;
		}
		else {
			entry->m_unk0x54 = extra + 1.5f;
		}
	}

	return g_unk0x53e3c0->m_count;
}
