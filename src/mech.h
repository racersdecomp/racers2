#ifndef MECH_H
#define MECH_H

#include "aisupervisor.h"
#include "unk447190.h"
#include "minifig.h"
#include "pickup.h"

// Unit 0x445bd0 - 0x447190: the "BIG STOMPY MECH RACER" of the Mars levels (strings "game data\animation\bluemech\bluemech.*",
// "game data\sounds\mars\bluemech\*.vag", "cMechAIObject"). Two classes: the AI object cLegoMechRacer (aisupervisor.h,
// SIZE 0x228, vtable 0x53175c, made by FUN_004487b0 for kind 2) which owns a body, cMechBody (SIZE 0x3a0, vtable 0x531708 with the
// mobile body's vtable 0x5316b8 at +0x58). All names are guesses.

// The body of the mech: a cWalkerSkeleton (skelmobile.h; its constructor 0x452460 is called by 0x445ec0) with six
// footstep voices and steps (cWalkerSkeleton's 0x30c / 0x33c), plus the AI object that owns it.
// SIZE 0x3a0
// VTABLE: LEGORACERS2 0x531708 cObject
// VTABLE: LEGORACERS2 0x5316b8 cMobilePhysics
class cMechBody : public cWalkerSkeleton {
public:
	cMechBody(sSkeletonDesc* p_desc); // 0x445ec0

	virtual void ProcessMessage(const String24* p_name, void* p_data); // 0x4466c0 (cObject slot 15)
	virtual int SpecialCameraControl(int p_a, int p_b);                     // VTable0x44: 0x446350
	// FUNCTION: LEGORACERS2 0x445ee0 FOLDED
	virtual int VTable0x50() { return sizeof(*this); }            // 0x445ee0 (folded with cLegoSkeleton's)

	cUnk0x58Body* FUN_inline_Body() { return (cUnk0x58Body*) ((char*) this + 0x58); }

	cLegoMechRacer* m_unk0x39c;      // 0x39c
};

#endif // MECH_H
