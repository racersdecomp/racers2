#ifndef MECHAI_H
#define MECHAI_H

#include "aicontroller.h"

// Unit 0x4597b0 - 0x45b1d0: the AI driver of a Mech ("cMechAIObject", 0x5435ac), 0x2e0 bytes. A sibling of
// cAIController: both derive from cAIObject (aicontroller.h, the evidence is there). It overrides the update (slot 6),
// reset (0x50), size (0x54), 0x5c and respawn (0x60) with variants of cAIController's code that use this unit's own
// constants and do not use weapons. The state-7 handler 0x45a4e0 (cAIObject::FUN_0045a4e0) and the base's slot 4
// (0x459950) are in this unit.
//
// SIZE 0x2e0
// VTABLE: LEGORACERS2 0x53226c
class cMechAIObject : public cAIObject {
public:
	cMechAIObject(sObjectDesc* p_desc); // 0x459910

	virtual int UpdateObject(float p_time); // VTable0x18: 0x459ad0
	virtual void VTable0x50();            // 0x4599a0
	// FUNCTION: LEGORACERS2 0x459940
	virtual int VTable0x54() { return sizeof(*this); }
	virtual void VTable0x5c();            // 0x459ab0
	virtual void VTable0x60();            // 0x45ae60

	void FUN_00459ed0(float p_time);      // steering decision, writes m_input
	void FUN_0045a740();                  // choose the object to steer around
	int FUN_0045a8c0();                   // avoid a car: 1 = a manoeuvre was started
	int FUN_0045ab70();                   // avoid a bonus object
	void FUN_0045b060(float p_time);      // choose the driving direction along the track
};

// VTABLE: LEGORACERS2 0x53225c
class cRegisterMechAIObject : public cObjectFactory {
public:
	cRegisterMechAIObject(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc); // 0x4598e0
};

#endif // MECHAI_H
