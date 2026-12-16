#ifndef SKELMOBILE_H
#define SKELMOBILE_H

#include "skeleton.h"

class cSoundVoice;

// Unit 0x452360 - 0x453320: cWalkerSkeleton, a cSkeleton (skeleton.h, constructor 0x4c1ee0, 0x2a4 bytes)
// that walks: it keeps itself upright on the ground it stands on, turns towards a heading and plays
// footstep sounds at given animation frames. 0x39c bytes. The class name is a guess.
//
// There is no factory and no plain instance: the constructor 0x452460 is called only by the three
// subclasses, all 0x3a0 bytes (one pointer to their owner at 0x39c):
//   cBergBody (bergai.h, 0x43e0c0), cMechBody (mech.h, 0x445ec0), cLegoSkeleton (minifig.h, 0x44ec20).
// Their vtables (0x531370 / 0x531708 / 0x531b90 and the body vtables at +0x58) keep this class's
// slots 8, 9 (0x452fc0 / 0x452dd0), body slots 11 - 13 (0x43e9d0 / 0x43e9e0 thunks, 0x452b30) and
// cSkeleton's others.
//
// Kept free of game headers on purpose (only skeleton.h and soundmanager.h): minifig.h,
// bonussupport.h and mech.h derive from it.

class cLegoRacer; // aisupervisor.h: the driver / owner at 0x2a4
struct cCollisionInfo; // collisiongrid.h

// A footstep: when the animation reaches frame m_unk0x00 the voice m_unk0x08 (-1: none) plays.
// SIZE 0x0c
struct sSkelStep {
	float m_unk0x00; // 0x00 frame
	float m_unk0x04; // 0x04
	int m_unk0x08;   // 0x08 index into sSkelFootsteps::m_voices
};

// The footstep sounds (0x304 - 0x39c of the object). The original reaches the voices through a
// pointer to this block (0x451210: base 0x304, entries at +0x0c / +0x08).
// SIZE 0x98
struct sSkelFootsteps {
	int m_on;                // 0x00 (0x304)
	int m_numVoices;         // 0x04 (0x308)
	cSoundVoice* m_voices[8]; // 0x08 (0x30c)
	int m_next;              // 0x28 (0x32c) next step
	float m_lastFrame;       // 0x2c (0x330)
	int m_wrapped;           // 0x30 (0x334)
	int m_numSteps;          // 0x34 (0x338)
	sSkelStep m_steps[8];    // 0x38 (0x33c)
};

// SIZE 0x39c
// VTABLE: LEGORACERS2 0x531e78 cObject
// VTABLE: LEGORACERS2 0x531e28 cMobilePhysics
class cWalkerSkeleton : public cSkeleton {
public:
	cWalkerSkeleton(sInitSkeleton& p_desc); // 0x452460, out of line

	void InitialiseWalkingValues(cLegoRacer* p_owner, int p_a);
	void MoveWalkerSkeleton(float p_time, int p_a);
	void SetForwardDirFromQuat(const Quaternion& p_rot);
	void SteerWalkerSkeletonByAngle(float p_time);
	void ProcessFootsteps(int p_index);

	int UpdatePhysics(); // 0x452fc0 (and the body's slot 11, thunk 0x43e9d0)
	int PreparePhysics(); // 0x452dd0 (and the body's slot 12, thunk 0x43e9e0)
	int GetObjectSize(); // VTable0x50: 0x4524b0: size
	int PreventCollisionImpulse(cCollisionInfo* p_contact); // 0x452b30 (the body's slot 13)

	cLegoRacer* m_unk0x2a4;       // 0x2a4 owner (flags at +0xd8, surface record at +0xe4, 0xfc)
	unsigned int m_unk0x2a8;     // 0x2a8
	Vector m_surfaceNormal;            // 0x2ac
	Vector m_unk0x2b8;            // 0x2b8 PS2? ForwardDirFromQuat
	Vector m_unk0x2c4;            // 0x2c4
	Vector m_unk0x2d0;            // 0x2d0
	Vector m_lastGroundContact;            // 0x2dc
	int m_unk0x2e8;              // 0x2e8
	int m_unk0x2ec;              // 0x2ec
	float m_unk0x2f0;            // 0x2f0
	float m_unk0x2f4;            // 0x2f4
	float m_unk0x2f8;            // 0x2f8 timer
	int m_unk0x2fc;              // 0x2fc
	int m_unk0x300;              // 0x300
	sSkelFootsteps m_footsteps; // 0x304
	void SteerWalkerSkeleton(Quaternion&); // PS2 (no PC body; return type assumed)
};

#endif // SKELMOBILE_H
