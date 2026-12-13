#ifndef OILSLICK_H
#define OILSLICK_H

#include "overlay.h" // sVec2
#include "pickup.h"
#include "bonussupport.h"

// One vertex of the quad the oil slick draws, 0x18 bytes.
// 32-bit colour, 0xAARRGGBB.
struct sOilColour {
	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

struct sOilVertex {
	// Written out (same code as the implicit one) so that the folded empty constructor has source lines when the
	// linker keeps this copy (tools/icffold.py).
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sOilVertex() {}

	Vector m_pos;         // 0x00
	sOilColour m_colour; // 0x0c
	sVec2 m_uv[1];       // 0x10 (an array of one: built through the vector constructor iterator, 0x409190)
};

// Author form (A6, crk1 PLAUSIBLE): the first two fields sit in a base with its own constructor, so the type store and
// the store at +0x08 belong to two constructors (the original orders the vector-constructor pushes among them;
// vc6_scheduling.md 7.5). Which of the two fields was the sub-object in the original is a guess.
struct sOilQuadHead {
	sOilQuadHead(int p_type) : m_unk0x00(p_type) {}

	int m_unk0x00;          // 0x00: 2
	int m_unk0x04;          // 0x04: 5
};
// The primitive handed to the renderer sink (cBonusSink::VTable0x00(3, 0, &quad, 100)), 0x70 bytes.
struct sOilQuad : public sOilQuadHead {
	sOilQuad() : sOilQuadHead(2), m_unk0x08(0) {}

	short m_unk0x08;        // 0x08
	int m_unk0x0c;          // 0x0c: texture handle
	sOilVertex m_v[4];      // 0x10
};

// What the oil slick's owner (the racer that dropped it) looks like from here. Provisional.
// 0x4c4200 is cTerrain2::GetSupportPoint (the race terrain, gpRaceData->m_unk0x48).

class cOilOwnerPart {
public:
	char m_unk0x00[0x214];     // 0x00
	unsigned char m_unk0x214;  // 0x214
};

// (the owner is the racer: aisupervisor.h cLegoRacer / unk447190.h cLegoNormalRacer, whose 0x1f8 is this part)/n
// The oil slick weapon: a quad lying on the ground that spins out karts driving over it. Name
// from the texture "oilslick.tga". A cLegoWeapon subclass (states 4 = active). Vtable 0x53396c.
// SIZE 0x220
// VTABLE: LEGORACERS2 0x53396c cObject
// VTABLE: LEGORACERS2 0x53391c cMobilePhysics
class cWeaponOilslick : public cLegoWeapon {
public:
	// FUNCTION: LEGORACERS2 0x485d30 FOLDED
	virtual float GetVersionNumber() const { return 1.0f; }
	static const float m_MaxOilTime; // PS2 cWeaponOilslick::m_MaxOilTime (0x533910)
	static const float m_FadeDownTime; // PS2 cWeaponOilslick::m_FadeDownTime (0x533914)
	static float m_SplatSize; // PS2 cWeaponOilslick::m_SplatSize (0x533918)
	static float m_SplatSizeSQ; // PS2 cWeaponOilslick::m_SplatSizeSQ (0x5758d8)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWeaponOilslick(sGeneralMobileDesc* p_desc); // 0x488970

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
