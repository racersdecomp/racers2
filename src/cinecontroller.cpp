#include "speedconv.h"
#include "racestart.h"
#include "gamestatics.h"
#include "cinematicmanager.h"

#include "maths.h"
#include "terrain.h"
#include "random.h"
#include "aisupervisor.h"
#include "cineslot.h"

// Unit 0x45c230 - 0x45c490. Static initialisers in order: 2 pi (0x45c230/0x45c240), RS_PowerBias
// (0x45c250/0x45c260), RS_PowerRate (0x45c280/0x45c290), NoName (0x45c2b0/0x45c2c0),
// MF_IntoRunBlend (0x45c2d0/0x45c2e0), MF_BuilderAnimBlend (0x45c300/0x45c310). The destructor at 0x45c340
// (stores the abstract base's vtable 0x5324a0, deletes if bit 0 is set) is shared by both classes'
// vtables; the base class has pure virtuals in slots 1 to 5.

// FUNCTION: LEGORACERS2 0x45c330
cCinematicGameInterfaceLR2::cCinematicGameInterfaceLR2()
{
}

// FUNCTION: LEGORACERS2 0x45c360
int cCinematicGameInterfaceLR2::GetNumViewports()
{
	return gpRaceData->m_unk0x00 == 1 ? 2 : 1;
}

// FUNCTION: LEGORACERS2 0x45c370
int cCinematicGameInterfaceLR2::GetViewportCamera(int p_slot)
{
	return g_unk0x5544dc[p_slot];
}

// Fill p_entries with one candidate shot per player: the player's car is the followed object, the
// priority comes from the AI object (at least 8 for the player the slot belongs to).
// FUNCTION: LEGORACERS2 0x45c380
int cCinematicGameInterfaceLR2::BuildShotList(int p_slot, int p_count, void* p_entries)
{
	float extra = (GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * 3.0f;
	sCineEntry* entry = (sCineEntry*) p_entries;
	for (int i = 0; i < gpRaceData->m_count; i++) {
		cLegoRacer* player = (cLegoRacer*) gpRaceData->m_players[i];
		entry[i] = g_unk0x56fa28;
		int priority = player->GetCinematicInterestRating();
		if (p_slot == *(int*) ((char*) player + 0x58) && priority < 8) {
			priority = 8;
		}
		// match-only: the object pointer read twice, not named (one local fewer moves the inline Next()'s ids; X17)
		entry[i].m_unk0x34 = *(char**) ((char*) player + 0x1e8) ?(cCineTarget*) (*(char**) ((char*) player + 0x1e8) + 0x58) : 0;
		entry[i].m_unk0x04 = priority;
		entry[i].m_unk0x58 = 7.5f;
		if (priority == 9) {
			entry[i].m_unk0x54 = 1.5f;
		}
		else {
			entry[i].m_unk0x54 = extra + 1.5f;
		}
	}

	return gpRaceData->m_count;
}

// SYNTHETIC: LEGORACERS2 0x45c340
// cCinematicGameInterface::`scalar deleting destructor'

// Out of line and not annotated: the original's copy is folded into the shared function named in the comment
// (an inline body folds into a different shared group in our link).
// Slots 1 and 2: the shared empty function 0x479030.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cCinematicGameInterfaceLR2::VTable0x04()
{
}

// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cCinematicGameInterfaceLR2::VTable0x08()
{
}
