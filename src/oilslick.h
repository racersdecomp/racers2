#ifndef OILSLICK_H
#define OILSLICK_H

#include "pickup.h"
#include "quadprim.h"

// What the oil slick's owner (the racer that dropped it) looks like from here. Provisional.
// 0x4c4200 is cTerrain2::GetSupportPoint (the race terrain, gpRaceData->m_pBaseTerrain).

class cOilOwnerPart {
public:
	char m_unk0x00[0x214];     // 0x00
	unsigned char m_unk0x214;  // 0x214
};

// (the owner is the racer: aisupervisor.h cLegoRacer / unk447190.h cLegoNormalRacer, whose 0x1f8 is this part)/n
// cWeaponOilslick::m_unk0x188: falling until DropASplat has laid the quad, then on the ground (timed, then
// faded out). UNSURE-NAME
enum eOilSlickState {
	tOilSlickDropping = 1,
	tOilSlickOnGround = 2
};

// The oil slick weapon: a quad lying on the ground that spins out karts driving over it. Name
// from the texture "oilslick.tga". A cLegoWeapon subclass (states 4 = active). Vtable 0x53396c.
// SIZE 0x220
// VTABLE: LEGORACERS2 0x53396c cObject
// VTABLE: LEGORACERS2 0x53391c cMobilePhysics
class cWeaponOilslick : public cLegoWeapon {
public:
	// FUNCTION: LEGORACERS2 0x485d30 FOLDED
	virtual float GetTotalWeaponEffectTime() { return 1.0f; }
	static const float m_MaxOilTime; // PS2 cWeaponOilslick::m_MaxOilTime (0x533910)
	static const float m_FadeDownTime; // PS2 cWeaponOilslick::m_FadeDownTime (0x533914)
	static float m_SplatSize; // PS2 cWeaponOilslick::m_SplatSize (0x533918)
	static float m_SplatSizeSQ; // PS2 cWeaponOilslick::m_SplatSizeSQ (0x5758d8)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWeaponOilslick(sInitLegoWeapon* p_desc); // 0x488970

	void InitialiseObject();                 // slot 4: 0x4889f0
	void ShutDownObject();                 // slot 7: 0x485f90 (shared with cWeaponIcespikes)
	int UpdateObject(float p_dt);          // VTable0x18: slot 6: 0x488bb0
	// FUNCTION: LEGORACERS2 0x4889e0
	virtual int GetObjectSize() { return sizeof(*this); }
	virtual void ActivateWeapon(cLegoRacer* p_a);    // 0x488b00
	virtual void UseWeapon();           // 0x488b20
	virtual void DeactivateWeapon();           // 0x488b70
	void Render();                 // slot 12: 0x488d60

	int DropASplat();

	int m_unk0x194;      // 0x194: texture handle
	sOilQuad m_quad;     // 0x198
	Vector m_unk0x208;    // 0x208: centre
	Vector m_unk0x214;    // 0x214: ground normal
};

#endif // OILSLICK_H
