#ifndef BONUSPICKUP_H
#define BONUSPICKUP_H

#include "gmglobals.h"

#include "factoryrefs.h"
#include "generalmobile.h"
#include "hullmodel.h"
#include "terrain.h"
#include "visualise.h"
#include "effectsmanager.h"

// sColour (4-byte colour passed by value; constructor from 0xRRGGBB at 0x474280): visualise.h.

// Draws something at a position (0x473fb0). The chain g_unk0x5543f8 -> 0xa4 -> 0x64 reaches it:
// the effects manager's cExplosionManager (effectsmanager.h).
typedef cExplosionManager cUnk0x496130;

class cUnk0x496120 {
public:
	cUnk0x496130* FUN_00496130(); // 0x496130: returns m_unk0x64

	char m_unk0x00[0x64];         // 0x00
	cUnk0x496130* m_unk0x64;      // 0x64
};

// g_unk0x5543f8 is the Game Manager (cGameManager): gamemanager.h / factoryrefs.h.

// The object behind 0x5544a4 is cWeaponsManager (pickupmanager.h).

// Bounds source behind the structure at 0x53e3c0 (+0x48): the terrain (cTerrain2, terrain2.h)
// (GetPmin / GetPmax fill and return the bounds corners).
typedef cTerrain2 cUnk0x4c4140;



// Bonus pickup object, 0x1c4 bytes. Registered with the object factory as "cBonusPickup" (type 10).
// It owns a child cGeneralMobile (m_unk0x184) used as the visible model.
// VTABLE: LEGORACERS2 0x5344e0 cObject
// VTABLE: LEGORACERS2 0x534490 cMobilePhysics
class cBonusPickup : public cGeneralMobile {
public:
	cBonusPickup(sObjectDesc* p_desc);
	virtual ~cBonusPickup();
	virtual void InitialiseObject();
	virtual void ShutDownObject();
	virtual int UpdateObject(float p_time); // VTable0x18
	virtual int VTable0x20();
	virtual void Render(); // vtable+0x30
	virtual int VTable0x34(sContact* p_contact); // cMobilePhysics slot 0x34

	void StateActive(float p_time);
	void StateInAir(float p_time);
	void SetState(int p_mode, Vector* p_a, Vector* p_b);
	int IgnoreRacerCollision();

	int m_unk0x180;       // 0x180: state, 0..4
	cGeneralMobile* m_unk0x184; // 0x184
	float m_unk0x188;     // 0x188
	float m_unk0x18c;     // 0x18c
	float m_unk0x190;     // 0x190
	Vector m_unk0x194;     // 0x194
	Vector m_unk0x1a0;     // 0x1a0
	Vector m_unk0x1ac;     // 0x1ac
	Vector m_unk0x1b8;     // 0x1b8
};

#endif // BONUSPICKUP_H
