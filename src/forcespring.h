#ifndef FORCESPRING_H
#define FORCESPRING_H

#include "checkpoint.h" // sVec3Init
#include "collisiongrid.h"
#include "constraint.h"
#include "objectfactory.h"

// A constraint between two bodies that the force list (below) solves each step: the cUnk0x531adc
// base (constraint.h) with an extra vtable at 0x536ca4 and a flag at 0xbc. Built in place, 128 at a
// time, by the list's constructor at 0x4e66c9 (not decompiled here), which stores the intermediate
// vtable 0x5368e0 before this one. The name is a guess.

// The intermediate class whose vtable 0x5368e0 (only the destructor, like 0x531adc) the list's
// initialiser stores between the base's and cForceConstraint's. No name evidence. The flag at 0xbc
// is this class's: its zero store comes before this vtable store (init-list members precede the
// vptr store in VC6 constructors), so the 0xb0 block is placed here as well.
// VTABLE: LEGORACERS2 0x5368e0
class cUnk0x5368e0 : public cUnk0x531adc {
public:
	cUnk0x5368e0() : m_unk0xbc(0) {}

	char m_unk0xb0[0x0c]; // 0xb0
	int m_unk0xbc;        // 0xbc set to 1 by FUN_004fba30
};

// VTABLE: LEGORACERS2 0x536ca4
// SIZE 0xcc
class cForceConstraint : public cUnk0x5368e0 {
public:
	cForceConstraint() {}
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int VTable0x04() { return 1; } // 0x403920
	virtual int FUN_004fba30();            // slot 2: set up (returns 0)
	virtual int FUN_004fbab0();            // slot 3: solve

	sVec3 m_unk0xc0;      // 0xc0
};

// What a contact's shapes are (a cUnk0x54, stubs.h) with the one virtual this unit calls: slot 0x38,
// told about the contact when both bodies of a contact are dynamic.
class cForceShapeView {
public:
	virtual int VTable0x00(int);
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38(sContact* p_contact); // contact notification
};

// List of constraints, one global instance at 0x67dd40 (constructed at 0x4e66c9). Vtable 0x536c50.
// The name is a guess.
// VTABLE: LEGORACERS2 0x536c50
class cForceList : public cObject {
public:
	// Inline: the original has no out-of-line constructor. 0x4e66c0 is g_forceList's compiler-generated
	// dynamic initialiser (this constructor inlined, absolute this = 0x67dd40), which the CRT calls with
	// no this; a thiscall constructor annotated there made the hook harness construct at ecx garbage.
	cForceList() : cObject(14, 0, 0), m_count(0) {}
	virtual int VTable0x50(); // 0x4e6730: size getter
	void FUN_004fbe50();                                           // empty the list
	void FUN_004fbe60(sContact* p_contacts, int p_count);   // add constraints for the contacts
	int VTable0x20();  // 0x4fbf90: slot 3 of every constraint
	int VTable0x24();  // 0x4fbf50: slot 2 of every constraint

	cForceConstraint m_constraints[0x80]; // 0x58
	int m_count;                           // 0x6658
};

// VTABLE: LEGORACERS2 0x537208
class cForceSpringFactory : public cObjectFactory {
public:
	cForceSpringFactory(const char* p_name) : cObjectFactory(p_name) {}
	// FUNCTION: LEGORACERS2 0x4038f0 FOLDED
	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc) { return 0; } // 0x4038f0
};

// VTABLE: LEGORACERS2 0x537218
class cForceUniJointFactory : public cObjectFactory {
public:
	cForceUniJointFactory(const char* p_name) : cObjectFactory(p_name) {}
	// FUNCTION: LEGORACERS2 0x4038f0 FOLDED
	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc) { return 0; } // 0x4038f0
};

#endif // FORCESPRING_H
