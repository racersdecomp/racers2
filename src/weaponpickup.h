#ifndef WEAPONPICKUP_H
#define WEAPONPICKUP_H

#include "generalstatic.h"
#include "objectfactory.h"
#include "unk679e34.h"

class cGeneralMobile;
class cSoundVoice;

// Unit 0x489060 - 0x489a10: cWeaponPickup, the floating weapon brick ("PowerupBrick").
// It is a cGeneralStatic (constructor 0x489220 calls 0x4a3cd0) that overrides a few slots.

// Object at 0x5544a4 (pickup manager): cWeaponsManager (pickupmanager.h); slot 4 of 0x4892a0 registers,
// 0x4911e0 draws a pickup. cCollisionSystem::DisableCollisions: unk679e34.h (frees a collision body).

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

// cWeaponPickup::m_state / SetStatus. UNSURE-NAME: no PS2 enum; names from what SetStatus and UpdateObject do.
enum eWeaponPickupStatus {
	tWeaponPickupDisabled = 0,   // hidden for good (time attack)
	tWeaponPickupRespawning = 1, // waits m_SpawnTime, then available
	tWeaponPickupAvailable = 2,  // floating brick shown, collisions on
	tWeaponPickupCollected = 3   // hidden for m_WaitTime, then respawning
};

// SIZE 0xd0
// VTABLE: LEGORACERS2 0x533a38 cObject
// VTABLE: LEGORACERS2 0x5339e8 cAtomPhysics
class cWeaponPickup : public cGeneralStatic {
public:
	virtual void ProcessMessage(String24& p_event, void* p_data); // out of line empty (PS2)
	static const float m_SpawnTime; // PS2 cWeaponPickup::m_SpawnTime (0x5339e0)
	static const float m_WaitTime; // PS2 cWeaponPickup::m_WaitTime (0x5339e4)
	cWeaponPickup(sInitGeneralStatic* p_desc);
	~cWeaponPickup();

	void InitialiseObject();        // slot 4 (0x4892a0): initialise
	int UpdateObject(float p_time); // VTable0x18: slot 6 (0x489600): state machine
	void ShutDownObject();        // slot 7 (0x4895b0): shut down
	void Render();        // slot 12 (0x489980; cObject slot 0x30)
	// FUNCTION: LEGORACERS2 0x489250
	virtual int GetObjectSize() { return 0xd0; }
	virtual int PreventCollisionImpulse(cCollisionInfo* p_contact); // cAtomPhysics slot 0x34 (0x489860; PS2 PreventCollisionImpulse)

	void SetStatus(int p_state);
	void UpdateFloatingBrick(float p_dt);
	void PlayPickupSound();

	int m_state;      // 0xb4
	float m_timer;    // 0xb8
	int m_unk0xbc;    // 0xbc
	cGeneralMobile* m_child; // 0xc0 the spinning brick model
	float m_unk0xc4;  // 0xc4
	float m_unk0xc8;  // 0xc8
	cSoundVoice* m_sound; // 0xcc
};

// VTABLE: LEGORACERS2 0x533a8c
class cRegisterWeaponPickup : public cObjectFactory {
public:
	cRegisterWeaponPickup(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4899d0
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cWeaponPickup((sInitGeneralStatic*) p_desc); }
};

extern cRegisterWeaponPickup g_weaponPickupFactory;

#endif // WEAPONPICKUP_H
