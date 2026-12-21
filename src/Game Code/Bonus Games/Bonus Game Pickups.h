#ifndef BONUSPICKUP_H
#define BONUSPICKUP_H


#include "Engine/Objects/GenMobile.h"
#include "Engine/Collision/Hull Model.h"
#include "Game Code/Effects/Effects Manager.h"

// The explosion colour is a cBGRA passed by value (BGRA.h; 0xffff00 converts through cBGRA(int), 0x474280).

// gTheGameManager is the Game Manager (cGameManager): Game Data.h / Ensure Objects Linked.h.

// The object behind 0x5544a4 is cWeaponsManager (Weapons Manager.h).




// cBonusPickup::m_pickupState (SetState). UNSURE-NAME
enum eBonusPickupState {
	tBonusPickupStateHidden = 0,  // not in play
	tBonusPickupStateActive = 1,  // on the track
	tBonusPickupStateCarried = 2, // picked up by the racer
	tBonusPickupStateInAir = 3,   // flying to the goal
	tBonusPickupStateDropped = 4  // knocked off the racer, can be picked up again
};

// Bonus pickup object, 0x1c4 bytes. Registered with the object factory as "cBonusPickup" (type 10).
// It owns a child cGeneralMobile (m_pickupModel) used as the visible model.
// Member names are UNSURE-NAME.
// VTABLE: LEGORACERS2 0x5344e0 cObject
// VTABLE: LEGORACERS2 0x534490 cMobilePhysics
class cBonusPickup : public cGeneralMobile {
public:
	cBonusPickup(sInitGeneralMobile* p_desc); // PS2 cBonusPickup(sInitGeneralMobile*)
	virtual ~cBonusPickup();
	virtual void InitialiseObject();
	virtual void ShutDownObject();
	virtual int UpdateObject(float p_time);
	virtual int UpdatePhysics();
	virtual void Render(); // vtable+0x30
	virtual int PreventCollisionImpulse(cCollisionInfo* p_contact); // cMobilePhysics slot 0x34

	void StateActive(float p_time);
	void StateInAir(float p_time);
	void SetState(int p_mode, Vector* p_a, Vector* p_b);
	int IgnoreRacerCollision();

	int m_PickupState;             // 0x180 eBonusPickupState
	cGeneralMobile* m_pPickupModel; // 0x184
	float m_FlightTime;            // 0x188 time in the InAir state
	float m_BobTime;               // 0x18c phase of the up-and-down bobbing
	float m_IgnoreRacerTime;       // 0x190 racers cannot pick it up while positive
	Vector m_FlightStart;          // 0x194 InAir: start point
	Vector m_FlightDelta;          // 0x1a0 InAir: goal minus start
	Vector m_BoundsMin;            // 0x1ac terrain bounds the pickup is clamped to
	Vector m_BoundsMax;            // 0x1b8
};

class cObjectFactory;
extern cObjectFactory* pRegisterBonusPickup;

#endif // BONUSPICKUP_H
