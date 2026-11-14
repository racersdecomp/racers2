#ifndef WEAPON_H
#define WEAPON_H

#include "generalmobile.h"

// Base class of the weapon objects (cSlizerDisk, cStealth, ...). Only its constructor is called
// by the units decompiled so far; the rest is provisional. It has no destructor of its own: the
// derived destructors tail-call cGeneralMobile's (0x4bcea0). The name is a guess.
// VTABLE: LEGORACERS2 0x5334ec cObject
// VTABLE: LEGORACERS2 0x53349c cMobileBody
class cWeapon : public cGeneralMobile {
public:
	cWeapon(sGeneralMobileDesc* p_desc); // 0x4813c0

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
