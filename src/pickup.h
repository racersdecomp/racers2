#ifndef PICKUP_H
#define PICKUP_H

#include "bonuspickup.h"
#include "generalmobile.h"
#include "thepits.h"

// Unit 0x481020 - 0x4815a0: the base of the pickups (cGeneralMobile subclass), and the two default
// descriptions of pickup objects built by the static initialisers 0x481050 and 0x481210. The class
// name is a guess from the model strings ("game data\common\pickups\pickup.md2").

// Manager the pickup tells about its state changes (pointer at 0x5544a4): cWeaponsManager =
// cUnk0x5544a4 (bonuspickup.h, see stubs_g6.h).

class cWeaponsManager; // pickupmanager.h

class cWeaponOwner; // weapon.h

// Description of a pickup object as the static initialisers build it. No longer used (the globals are
// sWeaponDescInit, weapondesc.h); kept because removing it shifts a G10 tie in mech.cpp (0x446790).
// SIZE 0xf0
struct sPickupDesc : public sGeneralMobileDesc {
	sPickupDesc(unsigned int p_flags, const char* p_model, unsigned int p_mobileFlags);
};

// States: 0 = waiting, 1 = taken, 2 = counting down, 3 = ready. Also the base of the weapons
// (cWeapon, weapon.h: cWeaponSlizer, cWeaponStealth, cWeaponIcespikes ...) and of cWeaponOilslick.
// SIZE 0x194
// VTABLE: LEGORACERS2 0x5334ec cObject
// VTABLE: LEGORACERS2 0x53349c cMobileBody
class cLegoWeapon : public cGeneralMobile {
public:
	cLegoWeapon(sGeneralMobileDesc* p_desc);
	// No destructor of its own: the derived destructors call cGeneralMobile's (0x4bcea0).

	void InitialiseObject();
	// 0x451be0 (jmp to cGeneralMobile's), folded with cThePits' copy in the original.
	void ShutDownObject() { ((cThePits*) this)->cThePits::ShutDownObject(); }
	int VTable0x18(float p_dt);
	virtual int VTable0x50();
	virtual float VTable0x54(); // 0x4ba130 (folded: return 0.0f)
	virtual void VTable0x58(int p_a);
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x5c() {}
	virtual void VTable0x60();
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int VTable0x64(int* p_out) { return 0; } // 0x403900 (the bloodhound overrides it: writes its target through p_out)

	void SleepWeaponCollision();
	void WakeWeaponCollision();
	void FUN_004814f0();
	int StealWeapon();
	void StealWeaponFinish(int p_a);

	int m_unk0x180;   // 0x180 kind (5 slizer disk, 7 stealth, 9 ice crystal)
	union {
		int m_state;     // 0x184
		int m_unk0x184;  // (weapon units' name)
	};
	int m_unk0x188;   // 0x188
	union {
		float m_timer;      // 0x18c
		float m_unk0x18c;   // (ice crystal)
		int m_unk0x18cInt;  // (stealth)
	};
	cWeaponOwner* m_unk0x190; // 0x190 the kart that owns / took it
};

#endif // PICKUP_H
