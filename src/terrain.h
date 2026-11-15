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

// Per-player record in sGameState (bonuspeople.cpp).
struct sBonusPlayerSlot {
	sVec3 m_unk0x00;              // 0x00
	char m_unk0x0c[0x344 - 0x0c]; // 0x0c
};

// Pointed to by g_unk0x53e3c0; m_unk0x48 is set to the current terrain object. The name is unknown.
// sg7 (sUnk0x53e3c0) and g16 (start lights) use the same global; g16 reads 0x00 - 0x10.
struct sGameState {
	int m_unk0x00;                // 0x00 (1: cinecontroller.cpp)
	int m_unk0x04;                // 0x04
	int m_unk0x08;                // 0x08
	int m_unk0x0c;                // 0x0c
	int m_unk0x10;                // 0x10
	int m_unk0x14;                // 0x14
	int m_count;                  // 0x18 number of players (camerarig.cpp)
	char m_unk0x1c[0x28 - 0x1c];  // 0x1c
	union {
		class cCamPlayer* m_players[8]; // 0x28 (camerarig.h view)
		class cBonusKart* m_karts[8];   // 0x28 (bonussupport.h view)
	};
	cObject* m_unk0x48;           // 0x48
	char m_unk0x4c[0x360 - 0x4c]; // 0x4c
	sBonusPlayerSlot m_unk0x360[8]; // 0x360 (the real extent is not known)
};

typedef sGameState sUnk0x53e3c0;

// The terrain object at sGameState::m_unk0x48 as the car and oil slick code use it: 0x4c4200 probes
// the ground below a point (legocar.cpp, oilslick.cpp; not decompiled).
class cUnk0x4c4200 {
public:
	int FUN_004c4200(sVec3* p_pos, void* p_out, sVec3* p_normal);
};

extern sGameState* g_unk0x53e3c0;

#endif // TERRAIN_H
