#ifndef PICKUP_H
#define PICKUP_H

#include "generalmobile.h"
#include "thepits.h"

// Unit 0x481020 - 0x4815a0: the base of the pickups (cGeneralMobile subclass), and the two default
// descriptions of pickup objects built by the static initialisers 0x481050 and 0x481210. The class
// name is a guess from the model strings ("game data\common\pickups\pickup.md2").

// Manager the pickup tells about its state changes (pointer at 0x5544a4): cWeaponsManager =
// cUnk0x5544a4 (bonuspickup.h, see stubs_g6.h).

class cWeaponsManager; // pickupmanager.h

class cLegoRacer; // aisupervisor.h

// UNSURE-NAME: cLegoWeapon::m_unk0x180, one value per weapon class (each constructor stores its own).
enum eWeaponKind {
	tWeaponTornado = 1,
	tWeaponShockwave = 2,
	tWeaponBloodhound = 3,
	tWeaponCorkscrew = 4,
	tWeaponSlizerDisk = 5,
	tWeaponThunderBall = 6,
	tWeaponStealth = 7,
	tWeaponOilSlick = 8,
	tWeaponIceCrystal = 9
};

// States: 0 = waiting, 1 = taken, 2 = counting down, 3 = ready. Also the base of the weapons
// (cWeapon, weapon.h: cWeaponSlizer, cWeaponStealth, cWeaponIcespikes ...) and of cWeaponOilslick.
// SIZE 0x194
// VTABLE: LEGORACERS2 0x5334ec cObject
// VTABLE: LEGORACERS2 0x53349c cMobilePhysics
class cLegoWeapon : public cGeneralMobile {
public:
	cLegoWeapon(sGeneralMobileDesc* p_desc);
	// No destructor of its own: the derived destructors call cGeneralMobile's (0x4bcea0).

	void InitialiseObject();
	// 0x451be0 (jmp to cGeneralMobile's), folded with cThePits' copy in the original.
	void ShutDownObject() { ((cThePits*) this)->cThePits::ShutDownObject(); }
	int UpdateObject(float p_dt); // VTable0x18
	// FUNCTION: LEGORACERS2 0x481400
	virtual int GetObjectSize() { return sizeof(*this); }
	virtual float GetVersionNumber() const; // 0x4ba130 (folded: return 0.0f; pickup.cpp)
	virtual void ActivateWeapon(cLegoRacer* p_a);
	virtual void UseWeapon(); // empty (pickup.cpp; the vtable slot holds the shared ret 0x479030)
	virtual void DeactivateWeapon();
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int GetWeaponTarget(cLegoRacer*& p_target) { return 0; } // 0x403900 (PS2 name; the bloodhound overrides it)

	void SleepWeaponCollision();
	void WakeWeaponCollision();
	void SelectWeapon();
	int StealWeapon();
	void StealWeaponFinish(cLegoRacer* p_a);

	eWeaponKind m_unk0x180; // 0x180 kind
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
	cLegoRacer* m_unk0x190; // 0x190 the kart that owns / took it
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void GetTotalWeaponEffectTime(); // PS2-DECL: cLegoWeapon::GetTotalWeaponEffectTime()
};

struct sWeaponDescInit;
extern sWeaponDescInit DefaultWeaponInit;

#endif // PICKUP_H
