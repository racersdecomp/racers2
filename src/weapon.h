#ifndef WEAPON_H
#define WEAPON_H

#include "generalmobile.h"
#include "soundmanager.h"
#include "thepits.h"
#include "pickup.h"
#include "aisupervisor.h"

// The kart's body objects the corkscrew pokes at (provisional views, offsets only).
// Object at kart+0x1e8: its velocity (a cMobilePhysics field) is at +0x118.
struct sWeaponKartBody {
	char m_unk0x00[0x118];
	Vector m_unk0x118; // 0x118
};

// Object at kart+0x1f8: a float at 0x22c.
struct sWeaponKartExtra {
	char m_unk0x00[0x22c];
	float m_unk0x22c; // 0x22c
};

// The object that carries a weapon (a racer's kart): the weapons keep a pointer to it at 0x190.
// Only the fields and slots the weapon units touch are declared; the real class is not decompiled
// (its slot 0x54 is a position getter, slot 0x58 is not used here). Provisional.
class cWeaponOwner : public cObject {
public:
	virtual int VTable0x50();
	virtual Vector* VTable0x54(); // position
	virtual Quaternion* VTable0x58(); // rotation (corkscrew.cpp)
	virtual void VTable0x5c(Vector* p_pos, int p_a);
	virtual void VTable0x60(Quaternion* p_rot, int p_a);

	// Flags of a kart's body part (0x44a4f0 returns it; bit 6 of byte 1 is tested).
	struct sUnk0x44a4f0 {
		char m_unk0x00;
		unsigned char m_unk0x01;
	};
	sUnk0x44a4f0* GetControlData(int p_a) { return (sUnk0x44a4f0*) ((cLegoRacer*) this)->GetControlData(p_a); } // (aisupervisor.h)
	Vector* GetLastGroundContact();
	Vector* GetSurfaceNormal();

	char m_unk0x58[0x60 - 0x58];
	int m_unk0x60;           // 0x60 collision body (corkscrew.cpp)
	char m_unk0x64[0x68 - 0x64];
	int m_unk0x68;           // 0x68 player type (1 = human)
	char m_unk0x6c[0x70 - 0x6c];
	float FUN_inline_Unk0x70() { return m_unk0x70; }
	float m_unk0x70;         // 0x70
	char m_unk0x74[0x0c];    // 0x74
	int m_unk0x80;           // 0x80
	int m_unk0x84;           // 0x84
	char m_unk0x88[0xa8 - 0x88];
	int m_unk0xa8;           // 0xa8
	char m_unk0xac[0xd8 - 0xac];
	unsigned int m_unk0xd8;  // 0xd8 flags
	int m_unk0xdc;           // 0xdc
	char m_unk0xe0[0x1e8 - 0xe0];
	sWeaponKartBody* m_unk0x1e8;   // 0x1e8
	char m_unk0x1ec[0x1f8 - 0x1ec];
	sWeaponKartExtra* m_unk0x1f8;  // 0x1f8
};

// Base class of the weapon objects (cWeaponSlizer, cWeaponStealth, cWeaponIcespikes ...): the pickup base
// cLegoWeapon (pickup.h; constructor 0x4813c0, vtables 0x5334ec / 0x53349c).
typedef cLegoWeapon cWeapon;

#endif // WEAPON_H
