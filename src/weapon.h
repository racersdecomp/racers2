#ifndef WEAPON_H
#define WEAPON_H

#include "generalmobile.h"
#include "soundmanager.h"
#include "thepits.h"
#include "pickup.h"
#include "aisupervisor.h"

// The object that carries a weapon (a racer's kart): the weapons keep a pointer to it at 0x190.
// Only the fields and slots the weapon units touch are declared; the real class is not decompiled
// (its slot 0x54 is a position getter, slot 0x58 is not used here). Provisional.
class cWeaponOwner : public cObject {
public:
	virtual int VTable0x50();
	virtual sVec3* VTable0x54(); // position

	// Flags of a kart's body part (0x44a4f0 returns it; bit 6 of byte 1 is tested).
	struct sUnk0x44a4f0 {
		char m_unk0x00;
		unsigned char m_unk0x01;
	};
	sUnk0x44a4f0* FUN_0044a4f0(int p_a) { return (sUnk0x44a4f0*) ((cAIObject*) this)->FUN_0044a4f0(p_a); } // (aisupervisor.h)
	sVec3* FUN_0043e9b0();
	sVec3* FUN_0043e9c0();

	char m_unk0x58[0x70 - 0x58];
	float FUN_inline_Unk0x70() { return m_unk0x70; }
	float m_unk0x70;         // 0x70
	char m_unk0x74[0x0c];    // 0x74
	int m_unk0x80;           // 0x80
	int m_unk0x84;           // 0x84
	char m_unk0x88[0xa8 - 0x88];
	int m_unk0xa8;           // 0xa8
	char m_unk0xac[0xd8 - 0xac];
	unsigned int m_unk0xd8;  // 0xd8 flags
};

// Base class of the weapon objects (cSlizerDisk, cStealth, cIceCrystal ...): the pickup base
// cPickup (pickup.h; constructor 0x4813c0, vtables 0x5334ec / 0x53349c).
typedef cPickup cWeapon;

#endif // WEAPON_H
