#ifndef TERRAIN_H
#define TERRAIN_H

#include "objectlist.h"

// Engine terrain object (0x4c81e0 - 0x4cb6d0, not decompiled), 0x4af0 bytes. Same shape as
// cGeneralStatic: a cObject part and a cUnk0x54 part at +0x58. Only what the game classes use is
// declared. Its vtable (0x536794 / 0x536744) has 21 slots; the extra one (slot 20) returns 0.
// VTABLE: LEGORACERS2 0x536794 cObject
// VTABLE: LEGORACERS2 0x536744 cUnk0x54
class cTerrain : public cObject, public cUnk0x54 {
public:
	cTerrain(sObjectDesc* p_desc); // 0x4c81e0
	~cTerrain();                   // 0x4c9210
	virtual void FUN_004a2f10();   // 0x4c84c0
	virtual void FUN_004a2fe0();   // 0x4c8fe0
	virtual int VTable0x50() { return 0; }

	char m_unk0xb4[0x4af0 - 0xb4];
};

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
	sFileName m_unk0x20;          // 0x20
	char m_unk0xa0[0x314 - 0xa0];
	sVec3 m_unk0x314;             // 0x314
	void* m_unk0x320;             // 0x320
	sInt4 m_unk0x324;             // 0x324
	int m_unk0x334;               // 0x334
	int m_unk0x338;               // 0x338
	int m_unk0x33c;               // 0x33c
	int m_unk0x340;               // 0x340
};

// The "Game Manager" data (pointer at 0x53e3c0).
// Pointed to by g_unk0x53e3c0; m_unk0x48 is set to the current terrain object. The name is unknown.
// sg7 (sUnk0x53e3c0) and g16 (start lights) use the same global; g16 reads 0x00 - 0x10.
struct sGameState {
	int m_unk0x00;                // 0x00 (1: cinecontroller.cpp)
	int m_unk0x04;                // 0x04
	int m_unk0x08;                // 0x08
	int m_unk0x0c;                // 0x0c
	int m_unk0x10;                // 0x10 (id of the map marker owner: mapmarker.cpp)
	int m_unk0x14;                // 0x14
	int m_numPlayers;             // 0x18
	int m_splitMode;              // 0x1c 1 = horizontal split, 2 = ... (hudpositions.cpp)
	int m_unk0x20;                // 0x20
	int m_unk0x24;                // 0x24
	struct sGamePlayer* m_players[8]; // 0x28 (gameview.h)
	cObject* m_unk0x48;           // 0x48 (a cUnk0x4c4140 to the reverb manager)
	sGamePlayerSlot m_slots[8]; // 0x4c (gameview.h, 0x344 bytes each)
};

typedef sGameState sUnk0x53e3c0;

// The initialised pointer at 0x53e3c0 = &g_unk0x5543f8 + 0x80ec (inside the Game Manager,
// gamemanager.h; defined in gamemgr.cpp).
extern sGameState* g_unk0x53e3c0;

// The settings part of the Game Manager (+0x130; the initialised pointer at 0x53e3bc). Offsets
// here are relative to +0x130: 0x98 = manager 0x1c8 etc.
struct sGameSettings {
	char m_unk0x00[0x98];
	float m_musicVolume; // 0x98
	char m_unk0x9c[0x14];
	int m_language;      // 0xb0
	char m_unk0xb4[0x164];
	int m_unk0x218;      // 0x218
};

extern sGameSettings* g_unk0x53e3bc;

#endif // TERRAIN_H
