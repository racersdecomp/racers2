#ifndef CONTACTRESPONSE_H
#define CONTACTRESPONSE_H

#include "Engine/Core/maths.h"

// Collision response helpers (unit 0x4fc030 - 0x4fc750): PS2 "Collision Physics.cpp", class cCollisionPhysics. The PS2
// map lists four functions in this order, TrackCollisionImpulse (456 B), ObjectCollisionImpulse (748 B),
// MoveEmbeddedMobiles (456 B), MoveEmbeddedObject (416 B), against PC 0x4fc050 (416 B), 0x4fc1f0 (752 B), 0x4fc580 and
// 0x4fc680; the PC callers push every argument and pop them (no this), so they are static members. 0x4fc4e0 and
// 0x4fc530 (EmbeddedPushFraction / InverseMassShares, names ours) have no PS2 symbol (the PS2 MoveEmbedded* call
// nothing: inlined there).
struct cCollisionInfo;
class cMobilePhysics;

// PS2 cPhysicsCollInfo (the CollisionCallBack argument): one body's view in the impulse code. No PS2 DWARF for it;
// member names are ours from use (UNSURE-NAME): RespondToCollisions' SetBodyRecord (Object Motion.cpp) stores the body's
// momenta addresses, inverse mass, inverse inertia and CoR; cCollisionPhysics fills the two impulses, which the caller then
// adds to the momenta (cLegoCar::CollisionCallBack scales them first).
class cPhysicsCollInfo {
public:
	Vector* m_pLinearMomentum;  // 0x00 &cMobilePhysics::m_p (PS2 P)
	Vector* m_pAngularMomentum; // 0x04 &cMobilePhysics::m_l (PS2 L)
	float m_invMass;            // 0x08 cMobilePhysics::m_invMass
	Matrix* m_pInvInertia;      // 0x0c &cMobilePhysics::m_invI (world inverse inertia)
	float m_CoR;                // 0x10 coefficient of restitution (cAtomPhysics::m_coR)
	Vector m_LinearImpulse;     // 0x14 result: added to the linear momentum
	Vector m_AngularImpulse;    // 0x20 result: added to the angular momentum
};

class cCollisionPhysics {
public:
	static void TrackCollisionImpulse(cPhysicsCollInfo& p_body, cCollisionInfo& p_contact);                             // 0x4fc050
	static void ObjectCollisionImpulse(cPhysicsCollInfo& p_a, cPhysicsCollInfo& p_b, cCollisionInfo& p_contact);        // 0x4fc1f0
	static void MoveEmbeddedMobiles(cMobilePhysics* p_a, cMobilePhysics* p_b, cCollisionInfo& p_contact);             // 0x4fc580
	static void MoveEmbeddedObject(cMobilePhysics* p_body, cCollisionInfo& p_contact);                               // 0x4fc680
};

float EmbeddedPushFraction(float p_speed);                                          // 0x4fc4e0, UNSURE-NAME
void InverseMassShares(float p_massA, float p_massB, float* p_outA, float* p_outB); // 0x4fc530, UNSURE-NAME

#endif // CONTACTRESPONSE_H
