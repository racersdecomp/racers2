#ifndef PICKUP_H
#define PICKUP_H

#include "Engine/Objects/GenMobile.h"
#include "Game Code/Game Objects/The Pits.h"

// Unit 0x481020 - 0x4815a0: the base of the pickups (cGeneralMobile subclass), and the two default
// descriptions of pickup objects built by the static initialisers 0x481050 and 0x481210. The class
// name is a guess from the model strings ("game data\common\pickups\pickup.md2").

// The weapon tells cWeaponsManager (Weapons Manager.h) about its state changes.

class cWeaponsManager; // Weapons Manager.h

class cLegoRacer; // Lego Racer.h

// UNSURE-NAME: cLegoWeapon::m_kind, one value per weapon class (each constructor stores its own).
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

// cLegoWeapon::m_state. UNSURE-NAME: names from behaviour.
enum eWeaponState {
	tWeaponStateInactive = 0,  // in the manager's pool, no owner (InitialiseObject, DeactivateWeapon)
	tWeaponStateStolen = 1,    // StealWeapon .. StealWeaponFinish (PS2 WeaponIsStolen / GiveRacerStolenWeapon)
	tWeaponStateSelecting = 2, // ActivateWeapon: the selection timer runs (HUD "selecting")
	tWeaponStateReady = 3,     // SelectWeapon / timer expired: can be used or stolen (HUD "ready")
	tWeaponStateReleased = 4,  // the projectile has left the kart (bloodhound, corkscrew, icespikes UseWeapon;
	                           // slizer / thunderball launch); the manager treats it as used up
	tWeaponStateInUse = 5      // in use on the kart (nemesis, shockwave, stealth UseWeapon; slizer / thunderball
	                           // charging); HUD "fired"
};

// Description of a weapon: sInitGeneralMobile with no added members. Built from a mobile description temporary,
// then the name is replaced.
// SIZE 0xf0
struct sInitLegoWeapon : public sInitGeneralMobile {
	sInitLegoWeapon(const sInitGeneralMobile& p_desc, const char* p_name) : sInitGeneralMobile(p_desc)
	{
		ObjName = String24(p_name);
	}
};

// State: m_state (eWeaponState). Also the base of the weapons
// (cWeapon, Weapon.h: cWeaponSlizer, cWeaponStealth, cWeaponIcespikes ...) and of cWeaponOilslick.
// SIZE 0x194
// VTABLE: LEGORACERS2 0x5334ec cObject
// VTABLE: LEGORACERS2 0x53349c cMobilePhysics
class cLegoWeapon : public cGeneralMobile {
public:
	cLegoWeapon(sInitLegoWeapon* p_desc);
	// No destructor of its own: the derived destructors call cGeneralMobile's (0x4bcea0).

	void InitialiseObject();
	// 0x451be0 (jmp to cGeneralMobile's), folded with cThePits' copy in the original.
	void ShutDownObject();
	int UpdateObject(float p_dt); // VTable0x18
	// FUNCTION: LEGORACERS2 0x481400
	virtual int GetObjectSize() { return sizeof(*this); }
	// PS2 multidef; folds with cCamera's inline zero getters.
	// FUNCTION: LEGORACERS2 0x4ba130 FOLDED
	virtual float GetTotalWeaponEffectTime() { return 0.0f; }
	virtual void ActivateWeapon(cLegoRacer* p_a);
	virtual void UseWeapon(); // empty (Lego Weapons.cpp; the vtable slot holds the shared ret 0x479030)
	virtual void DeactivateWeapon();
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int GetWeaponTarget(cLegoRacer*& p_target) { return 0; } // 0x403900 (PS2 name; the bloodhound overrides it)

	void SleepWeaponCollision();
	void WakeWeaponCollision();
	void SelectWeapon();
	int StealWeapon();
	void StealWeaponFinish(cLegoRacer* p_a);

	eWeaponKind m_Kind;   // 0x180 UNSURE-NAME
	eWeaponState m_State; // 0x184
	int m_SubState;       // 0x188 each weapon class's own phase enum. UNSURE-NAME
	float m_Timer;        // 0x18c
	cLegoRacer* m_pOwnerRacer; // 0x190 the kart that owns / took it. UNSURE-NAME
};

extern sInitLegoWeapon DefaultWeaponInit;

#endif // PICKUP_H
