#ifndef WEAPON_H
#define WEAPON_H

#include "generalmobile.h"
#include "soundmanager.h"
#include "thepits.h"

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
	sUnk0x44a4f0* FUN_0044a4f0(int p_a);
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

// Base class of the weapon objects (cSlizerDisk, cStealth, ...). Only its constructor is called
// by the units decompiled so far; the rest is provisional. It has no destructor of its own: the
// derived destructors tail-call cGeneralMobile's (0x4bcea0). The name is a guess.
// VTABLE: LEGORACERS2 0x5334ec cObject
// VTABLE: LEGORACERS2 0x53349c cMobileBody
class cWeapon : public cGeneralMobile {
public:
	cWeapon(sGeneralMobileDesc* p_desc); // 0x4813c0

	int VTable0x18(float p_time);  // slot 6: 0x481470
	void FUN_004a2f10();           // slot 4: 0x481410
	// slot 7: 0x451be0 (jmp to cGeneralMobile's), folded with cThePits' copy in the original.
	void FUN_004a2fe0() { ((cThePits*) this)->cThePits::FUN_004a2fe0(); }
	virtual int VTable0x50();      // vtable+0x50: object size
	virtual float VTable0x54();    // vtable+0x54
	virtual void VTable0x58(int);  // vtable+0x58: 0x4814b0
	virtual void VTable0x5c();     // vtable+0x5c
	virtual void VTable0x60();     // vtable+0x60: 0x481500
	virtual int VTable0x64(float); // vtable+0x64: 0x403900

	int m_unk0x180; // 0x180 weapon kind (5 slizer disk, 7 stealth)
	int m_unk0x184; // 0x184 state (5 = idle)
};

#endif // WEAPON_H
