#ifndef WEAPONPICKUP_H
#define WEAPONPICKUP_H

#include "generalstatic.h"
#include "objectfactory.h"
#include "bonuspickup.h"
#include "eventnames.h"
#include "unk679e34.h"

// Unit 0x489060 - 0x489a10: cWeaponPickup, the floating weapon brick ("PowerupBrick").
// It is a cGeneralStatic (constructor 0x489220 calls 0x4a3cd0) that overrides a few slots.

// Sound/voice object held at +0xcc (created by FUN_004af2f0(1) slot 0x44). Names are guesses.
class cPickupSound {
public:
	virtual void VTable0x00() {}
	virtual void VTable0x04() {}
	virtual void VTable0x08(int p_a) {}
	virtual void VTable0x0c() {}
	virtual void VTable0x10() {}
	virtual void VTable0x14() {}
	virtual void VTable0x18(float p_a, float p_b) {}
	virtual void VTable0x1c(float p_a) {}
	virtual void VTable0x20() {}
	virtual void VTable0x24() {}
	virtual void VTable0x28() {}
	virtual void VTable0x2c() {}
	virtual void VTable0x30() {}
	virtual void VTable0x34() {}
	virtual void VTable0x38() {}
};

// Object at 0x5544a4 (pickup manager): cUnk0x5544a4 (bonuspickup.h); slot 4 of 0x4892a0 registers,
// 0x4911e0 draws a pickup. FUN_004b9830: unk679e34.h (frees a collision body).

// The brick's visual child object at +0xc0 (an object created from a description).
class cPickupChild : public cObject {
public:
	char m_unk0x58[0x08];
};

struct sHitParty {
	int m_unk0x00;
	cObject* m_owner; // 0x04
};

struct sHitInfo {
	char m_unk0x00[0x28];
	sHitParty* m_a; // 0x28
	sHitParty* m_b; // 0x2c
};

class sWeaponPickupHook {
public:
	int FUN_00489860(sHitInfo* p_hit);
};

// SIZE 0xd0
// VTABLE: LEGORACERS2 0x533a38 cObject
// VTABLE: LEGORACERS2 0x5339e8 cUnk0x54
class cWeaponPickup : public cGeneralStatic {
public:
	cWeaponPickup(sObjectDesc* p_desc);
	~cWeaponPickup();

	void FUN_004a2f10();        // slot 4 (0x4892a0): initialise
	int VTable0x18(float p_time); // slot 6 (0x489600): state machine
	void FUN_004a2fe0();        // slot 7 (0x4895b0): shut down
	void FUN_004aa790();        // slot 12 (0x489980; cObject slot 0x30)
	virtual int VTable0x50();   // slot 20 (0x489250): size

	void FUN_004896e0(int p_state);
	void FUN_004898a0(float p_dt);
	void FUN_00489850();

	int m_state;      // 0xb4
	float m_timer;    // 0xb8
	int m_unk0xbc;    // 0xbc
	cGeneralStatic* m_child; // 0xc0
	float m_unk0xc4;  // 0xc4
	float m_unk0xc8;  // 0xc8
	cPickupSound* m_sound; // 0xcc
};

// VTABLE: LEGORACERS2 0x533a8c
class cWeaponPickupFactory : public cObjectFactory {
public:
	cWeaponPickupFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // WEAPONPICKUP_H
