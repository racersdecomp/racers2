#ifndef MECHAI_H
#define MECHAI_H

#include "aicontroller.h"

// Unit 0x4597b0 - 0x45b1d0: the AI driver of a Mech ("cMechAIObject", 0x5435ac). It has the layout
// of cAIController (vtable 0x531f30, 0x2e8 bytes) up to 0x2e0 and the same slot 0 / 4 / 26 / 27
// code, so it is derived from it; it overrides the update (slot 6), reset (0x50), size (0x54),
// 0x5c and respawn (0x60) with variants of the base class' code that use this unit's own constants
// and do not use weapons. The original class is 0x2e0 bytes (no weapon timer / threshold at
// 0x2e0 / 0x2e4), which the derived class cannot express; VTable0x54 and the factory's allocation
// size use 0x2e0 as in the original. The state-7 handler 0x45a4e0 (FUN_0045a4e0) is called by
// cAIController's update and is a member of cAIController (aicontroller.h).
//
// VTABLE: LEGORACERS2 0x53226c
class cMechAIObject : public cAIController {
public:
	cMechAIObject(sObjectDesc* p_desc); // 0x459910

	virtual int VTable0x18(float p_time); // 0x459ad0
	virtual void VTable0x50();            // 0x4599a0
	// FUNCTION: LEGORACERS2 0x459940
	virtual int VTable0x54() { return 0x2e0; }
	virtual void VTable0x5c();            // 0x459ab0
	virtual void VTable0x60();            // 0x45ae60

	void FUN_00459ed0(float p_time);      // steering decision, writes m_input
	void FUN_0045a740();                  // choose the object to steer around
	int FUN_0045a8c0();                   // avoid a car: 1 = a manoeuvre was started
	int FUN_0045ab70();                   // avoid a bonus object
	void FUN_0045b060(float p_time);      // choose the driving direction along the track
};

// VTABLE: LEGORACERS2 0x53225c
class cMechAIObjectFactory : public cObjectFactory {
public:
	cMechAIObjectFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc); // 0x4598e0
};

#endif // MECHAI_H
