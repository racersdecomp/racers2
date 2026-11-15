#ifndef BONUSPICKUP_H
#define BONUSPICKUP_H

#include "factoryrefs.h"
#include "generalmobile.h"
#include "hullmodel.h"
#include "terrain.h"
#include "visualise.h"
#include "effectsmanager.h"

// sColour (4-byte colour passed by value; constructor from 0xRRGGBB at 0x474280): visualise.h.

// Draws something at a position (0x473fb0). The chain g_unk0x5543f8 -> 0xa4 -> 0x64 reaches it:
// the effects manager's cUnk0x4731f0 (effectsmanager.h).
typedef cUnk0x4731f0 cUnk0x496130;

class cUnk0x496120 {
public:
	cUnk0x496130* FUN_00496130(); // 0x496130: returns m_unk0x64

	char m_unk0x00[0x64];         // 0x00
	cUnk0x496130* m_unk0x64;      // 0x64
};

// cUnk0x5543f8 (g_unk0x5543f8): factoryrefs.h.

// Game object holder behind 0x5544a4 (HUD / event sink?).
class cUnk0x5544a4 {
public:
	void FUN_004917c0(cObject* p_object);
	void FUN_004911e0(cObject* p_object); // draws a pickup (weaponpickup.cpp)
	class cPickup* FUN_00490130(int p_a); // looks a racer's pickup up (stealth.cpp)
	// Told about a pickup's state changes (pickup.cpp).
	void FUN_00490170(cObject* p_pickup, int p_a);
	void FUN_004901b0(cObject* p_pickup, int p_a);
	void FUN_00490210(cObject* p_pickup, int p_a);
	void FUN_00490250(cObject* p_pickup, int p_a);
};

// Bounds source behind the structure at 0x53e3c0 (+0x48): hullmodel.h's sUnk0x4faef0Owner
// (FUN_004c4140 / FUN_004c41a0 fill and return the bounds corners).
typedef sUnk0x4faef0Owner cUnk0x4c4140;


extern cUnk0x5544a4* g_unk0x5544a4;

// Bonus pickup object, 0x1c4 bytes. Registered with the object factory as "cBonusPickup" (type 10).
// It owns a child cGeneralMobile (m_unk0x184) used as the visible model.
// VTABLE: LEGORACERS2 0x5344e0 cObject
// VTABLE: LEGORACERS2 0x534490 cMobileBody
class cBonusPickup : public cGeneralMobile {
public:
	cBonusPickup(sObjectDesc* p_desc);
	virtual ~cBonusPickup();
	virtual void FUN_004a2f10();
	virtual void FUN_004a2fe0();
	virtual int VTable0x18(float p_time);
	virtual int VTable0x20();
	virtual void FUN_004aa790(); // vtable+0x30
	virtual int VTable0x34(sContact* p_contact); // cMobileBody slot 0x34

	void FUN_00495ef0(float p_time);
	void FUN_00495ff0(float p_time);
	void FUN_00496250(int p_mode, sVec3* p_a, sVec3* p_b);
	int FUN_00496430();

	int m_unk0x180;       // 0x180: state, 0..4
	cGeneralMobile* m_unk0x184; // 0x184
	float m_unk0x188;     // 0x188
	float m_unk0x18c;     // 0x18c
	float m_unk0x190;     // 0x190
	sVec3 m_unk0x194;     // 0x194
	sVec3 m_unk0x1a0;     // 0x1a0
	sVec3 m_unk0x1ac;     // 0x1ac
	sVec3 m_unk0x1b8;     // 0x1b8
};

#endif // BONUSPICKUP_H
