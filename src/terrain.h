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
	cObject* m_players[4];        // 0x28
	char m_unk0x38[0x48 - 0x38];  // 0x38
	cObject* m_unk0x48;           // 0x48 (a cUnk0x4c4140 to the reverb manager)
};

typedef sGameState sUnk0x53e3c0;

extern sGameState* g_unk0x53e3c0;

#endif // TERRAIN_H
