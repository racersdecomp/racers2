#ifndef TERRAIN_H
#define TERRAIN_H

#include "objectlist.h"
#include "terrain2.h"
#include "hullmodel.h"
#include "brickcreation.h"

// Engine terrain object: cTerrain2 (terrain2.h, ci-engine g-unit).
typedef cTerrain2 cTerrain;

// Four ints cleared together (an inline member function).
struct sInt4 {
	void FUN_inline_Clear()
	{
		m_v[0] = 0;
		m_v[1] = 0;
		m_v[2] = 0;
		m_v[3] = 0;
	}

	int m_v[4];
};

// One of the eight player slots in the "Game Manager" data (0x344 bytes at 0x4c + 0x344 * n).
struct sGamePlayerSlot {
	int m_unk0x00;                // 0x00
	int m_unk0x04;                // 0x04
	int m_unk0x08;                // 0x08
	int m_unk0x0c;                // 0x0c
	int m_unk0x10;                // 0x10
	int m_unk0x14;                // 0x14
	int m_unk0x18;                // 0x18
	int m_unk0x1c;                // 0x1c
	sBrickCreationWrapper m_unk0x20; // 0x20 the car
	Vector m_unk0x314;             // 0x314
	void* m_unk0x320;             // 0x320
	sInt4 m_unk0x324;             // 0x324
	int m_unk0x334;               // 0x334
	int m_unk0x338;               // 0x338
	int m_unk0x33c;               // 0x33c
	int m_unk0x340;               // 0x340
};

// The "Game Manager" data (pointer at 0x53e3c0).
// Pointed to by gpRaceData; m_unk0x48 is set to the current terrain object. The name is unknown.
// sg7 (sUnk0x53e3c0) and g16 (start lights) use the same global; g16 reads 0x00 - 0x10.
// Per-player record in sGameState as bonuspeople.cpp uses it (= sGamePlayerSlot from 0x314).
struct sBonusPlayerSlot {
	Vector m_unk0x00;              // 0x00
	char m_unk0x0c[0x344 - 0x0c]; // 0x0c
};

struct sGameState {
	int m_unk0x00;                // 0x00 (1: cinecontroller.cpp)
	int m_unk0x04;                // 0x04
	int m_unk0x08;                // 0x08
	int m_unk0x0c;                // 0x0c
	int m_unk0x10;                // 0x10 (id of the map marker owner: mapmarker.cpp)
	int m_unk0x14;                // 0x14
	union {
		int m_numPlayers;         // 0x18
		int m_count;              // 0x18 number of players (camerarig.cpp)
	};
	int m_splitMode;              // 0x1c 1 = horizontal split, 2 = ... (hudpositions.cpp)
	float m_unk0x20;              // 0x20 (a time scale: bonusai.cpp)
	int m_unk0x24;                // 0x24
	union {
		struct sGamePlayer* m_players[8]; // 0x28 (gameview.h)
		class cCamPlayer* m_camPlayers[8]; // 0x28 (camerarig.h view)
		class cBonusKart* m_karts[8];   // 0x28 (bonussupport.h view)
	};
	cObject* m_unk0x48;           // 0x48 (a cUnk0x4c4140 to the reverb manager)
	sGamePlayerSlot m_slots[8]; // 0x4c (gameview.h, 0x344 bytes each)

	// Per-player record as bonuspeople.cpp sees it: starts at m_slots[i].m_unk0x314 (0x360 + 0x344 * i).
	struct sBonusPlayerSlot* FUN_inline_BonusSlot(int p_i) { return (struct sBonusPlayerSlot*) &m_slots[p_i].m_unk0x314; }
	int m_unk0x1a6c;            // 0x1a6c number of rows (backdrop.cpp, w/g11)
	int m_unk0x1a70[2];         // 0x1a70
	int m_kind[10];             // 0x1a78
	int m_item[10];             // 0x1aa0
	int m_value[10];            // 0x1ac8

	// The players of the race are the AI / driver objects (aisupervisor.h).
	class cLegoRacer* FUN_inline_Racer(int p_index) { return (class cLegoRacer*) m_players[p_index]; }
};

typedef sGameState sUnk0x53e3c0;

// The terrain object at sGameState::m_unk0x48 as the car and oil slick code use it: 0x4c4200 probes
// the ground below a point (legocar.cpp, oilslick.cpp; not decompiled).
class cUnk0x4c4200 {
public:
	int GetSupportPoint(Vector* p_pos, void* p_out, Vector* p_normal)
	{
		return ((cTerrain2*) this)->GetSupportPoint(p_pos, (Vector*) p_out, p_normal); // terrainquery.cpp
	}
};

// The initialised pointer at 0x53e3c0 = &g_unk0x5543f8 + 0x80ec (inside the Game Manager,
// gamemanager.h; defined in gamemgr.cpp).
extern sGameState* gpRaceData;

// sGameSettings (the pointer at 0x53e3bc): gamemanager.h.

#endif // TERRAIN_H
