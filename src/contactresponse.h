#ifndef CONTACTRESPONSE_H
#define CONTACTRESPONSE_H

#include "maths.h"

// Collision response helpers (unit 0x4fc030 - 0x4fc750): PS2 "Collision Physics.cpp", class cCollisionPhysics. The PS2
// map lists four functions in this order, TrackCollisionImpulse (456 B), ObjectCollisionImpulse (748 B),
// MoveEmbeddedMobiles (456 B), MoveEmbeddedObject (416 B), against PC 0x4fc050 (416 B), 0x4fc1f0 (752 B), 0x4fc580 and
// 0x4fc680; the PC callers push every argument and pop them (no this), so they are static members. 0x4fc4e0 and
// 0x4fc530 have no PS2 symbol (the PS2 MoveEmbedded* call nothing: inlined there).
struct cCollisionInfo;
class cMobilePhysics;

// PS2 cPhysicsCollInfo (the CollisionCallBack argument). A body in the impulse code: inverse mass (?) at 0x08, a matrix at 0x0c, restitution (?) at 0x10
// and two result vectors.
class cPhysicsCollInfo {
public:
	int m_unk0x00;           // 0x00
	int m_unk0x04;           // 0x04
	float m_unk0x08;         // 0x08
	Matrix* m_unk0x0c;    // 0x0c
	float m_unk0x10;         // 0x10
	Vector m_unk0x14;         // 0x14
	Vector m_unk0x20;         // 0x20
};

class cCollisionPhysics {
public:
	static void TrackCollisionImpulse(cPhysicsCollInfo& p_body, cCollisionInfo& p_contact);                             // 0x4fc050
	static void ObjectCollisionImpulse(cPhysicsCollInfo& p_a, cPhysicsCollInfo& p_b, cCollisionInfo& p_contact);        // 0x4fc1f0
	static void MoveEmbeddedMobiles(cMobilePhysics* p_a, cMobilePhysics* p_b, cCollisionInfo& p_contact);             // 0x4fc580
	static void MoveEmbeddedObject(cMobilePhysics* p_body, cCollisionInfo& p_contact);                               // 0x4fc680
};

float FUN_004fc4e0(float p_x);
void FUN_004fc530(float p_a, float p_b, float* p_outA, float* p_outB);

#endif // CONTACTRESPONSE_H
