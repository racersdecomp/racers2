#include "speedconv.h"
#include "contactresponse.h"
#include "collisiongrid.h"
#include "mobilebody.h"

#include "maths.h"

// Compilation unit 0x4fc030 - 0x4fc750 (0x4fc050 and 0x4fc1f0 are not decompiled yet). Starts with
// the compiler-generated initialiser of this unit's DOUBLE_PI (0x6f99cc) at 0x4fc030 / 0x4fc040.

// GLOBAL: LEGORACERS2 0x533b9c
const float g_unk0x533b9c = 0.06666667f;

// GLOBAL: LEGORACERS2 0x537234
const float g_unk0x537234 = 0.39999998f; // 0x3ecccccc

// The unit's inline vector helpers. The cross product by value stores z, x, y; the dot product sums
// ((z + y) + x). op65: the in-place cross is Vector::Cross (out-of-line copy 0x4d5be0); the by-value cross clears
// its result first and the dot's sum is not Vector::Dot's, so no Vector member reproduces these two (open).
static inline float ImpulseDot(const Vector& p_a, const Vector& p_b) // HELPER-FIT
{
	return (p_a.m_z * p_b.m_z + p_a.m_y * p_b.m_y) + p_a.m_x * p_b.m_x;
}

static inline Vector CrossZxy(const Vector& p_a, const Vector& p_b) // HELPER-FIT
{
	Vector r;
	// original: the result is cleared in member order before the z, x, y products; the dead stores number its
	// pieces first, so the dot of the result leads with z (X87-DOT-AFTER-CROSS)
	r.m_x = 0.0f;
	r.m_y = 0.0f;
	r.m_z = 0.0f;
	// match-only DOUBLE-PAREN: doubled product brackets, all six products alike
	r.m_z = ((p_a.m_x * p_b.m_y)) - ((p_a.m_y * p_b.m_x));
	r.m_x = ((p_a.m_y * p_b.m_z)) - ((p_a.m_z * p_b.m_y));
	r.m_y = ((p_a.m_z * p_b.m_x)) - ((p_a.m_x * p_b.m_z));
	return r;
}

// The same product written into a caller's vector (0x4fc1f0 keeps ONE such vector and ONE copy of it for
// both bodies: both share stack slots with nothing else of their kind, which fixes the frame order).
static inline void CrossZxy(Vector& p_out, const Vector& p_a, const Vector& p_b) // HELPER-FIT
{
	p_out.m_z = p_a.m_x * p_b.m_y - p_a.m_y * p_b.m_x;
	p_out.m_x = (p_a.m_y * p_b.m_z) - (p_a.m_z * p_b.m_y);
	p_out.m_y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
}

// Normal impulse against a fixed body: same as 0x4fc1f0 without the second body's terms
// (the caller has already multiplied the restitution at +0x10 by the other body's). Checked
// against the disassembly term by term (r x n, inertia, (I^-1 (r x n)) x r, j = k n, r x j).
// FUNCTION: LEGORACERS2 0x4fc050
void cCollisionPhysics::TrackCollisionImpulse(cPhysicsCollInfo& p_body, cCollisionInfo& p_contact)
{
	Vector zero(0.0f, 0.0f, 0.0f);
	Vector* lin = &p_body.m_LinearImpulse;
	*lin = zero;
	Vector* ang = &p_body.m_AngularImpulse;
	*ang = zero;
	cCollisionInfo* c = &p_contact;

	float dot = ImpulseDot(c->m_Normal, c->m_RelVel);
	if (dot < 0.0f) {
		float t = -((p_body.m_CoR + 1.0f) * dot);
		Vector r;
		CrossZxy(r, c->m_PointA, c->m_Normal);
		Vector u = r;
		u *= *p_body.m_pInvInertia;
		float k = t / (CrossZxy(u, c->m_PointA).Dot(c->m_Normal) + p_body.m_invMass);
		*lin = c->m_Normal;
		*lin *= k;
		ang->Cross(c->m_PointA, p_body.m_LinearImpulse);
	}
}

// Normal impulse between two bodies: contact point r_a = c+0x00 (relative to a), r_b = c+0x3c
// (relative to b), normal n = c+0x0c, relative velocity v = c+0x30. If approaching (n.v < 0):
// j = n * -(1 + e_a e_b)(n.v) / (inv_a + inv_b + n.((I_a^-1 (r_a x n)) x r_a) + n.((I_b^-1 (r_b x n)) x r_b));
// a gets +j and r_a x j, b gets -j and -(r_b x j) (results at body+0x14 / +0x20).
// FUNCTION: LEGORACERS2 0x4fc1f0
void cCollisionPhysics::ObjectCollisionImpulse(cPhysicsCollInfo& p_a, cPhysicsCollInfo& p_b, cCollisionInfo& p_contact)
{
	Vector zero(0.0f, 0.0f, 0.0f);
	Vector* linA = &p_a.m_LinearImpulse;
	*linA = zero;
	Vector* angA = &p_a.m_AngularImpulse;
	*angA = zero;
	Vector* linB = &p_b.m_LinearImpulse;
	*linB = zero;
	Vector* angB = &p_b.m_AngularImpulse;
	*angB = zero;
	cCollisionInfo* c = &p_contact;
	float dot = ImpulseDot(c->m_Normal, c->m_RelVel);
	if (dot < 0.0f) {
		float t = -((p_a.m_CoR * p_b.m_CoR + 1.0f) * dot);
		Vector r;
		Vector u;
		CrossZxy(r, c->m_PointA, c->m_Normal);
		u = r;
		u *= *p_a.m_pInvInertia;
		float termA = ImpulseDot(CrossZxy(u, c->m_PointA), c->m_Normal) + p_a.m_invMass;
		Vector* rb = &c->m_PointB;
		CrossZxy(r, *rb, c->m_Normal);
		u = r;
		u *= *p_b.m_pInvInertia;
		float termB = ImpulseDot(CrossZxy(u, *rb), c->m_Normal) + p_b.m_invMass;
		float k = t / (termA + termB);

		Vector j = c->m_Normal;
		j *= k;
		*linA = j;
		angA->Cross(c->m_PointA, j);
		*linB -= j;
		Vector rj;
		rj.Cross(*rb, j);
		*angB -= rj;
	}
}

// Push-out fraction for an embedded body from its approach speed: 0.3 at 5 or less, rising linearly to 0.7 at 20 and
// above. No PS2 symbol (inlined into the PS2 MoveEmbeddedObject); UNSURE-NAME.
// FUNCTION: LEGORACERS2 0x4fc4e0
float EmbeddedPushFraction(float p_speed)
{
	float clamped;
	if (p_speed < 5.0f) {
		clamped = 5.0f;
	} else if (p_speed > 20.0f) {
		clamped = 20.0f;
	} else {
		clamped = p_speed;
	}

	return (clamped - 5.0f) * g_unk0x537234 * g_unk0x533b9c + 0.3f;
}

// Splits a unit of weight between two masses in inverse proportion (half each when the masses sum below 1). No PS2
// symbol (inlined into the PS2 MoveEmbeddedMobiles); UNSURE-NAME.
// FUNCTION: LEGORACERS2 0x4fc530
void InverseMassShares(float p_massA, float p_massB, float* p_outA, float* p_outB)
{
	float sum = p_massA + p_massB;
	if (sum < 1.0f) {
		*p_outB = 0.5f;
		*p_outA = 0.5f;
		return;
	}

	*p_outA = p_massB / sum;
	*p_outB = p_massA / sum;
}

// FUNCTION: LEGORACERS2 0x4fc580
void cCollisionPhysics::MoveEmbeddedMobiles(cMobilePhysics* p_bodyA, cMobilePhysics* p_bodyB, cCollisionInfo& p_contact)
{
	if (!(p_contact.m_Flags & 2)) {
		float weightA;
		float weightB;
		InverseMassShares(p_bodyA->GetMass(), p_bodyB->GetMass(), &weightA, &weightB);
		Vector moveA = *p_bodyA->GetPos();
		Vector moveB = *p_bodyB->GetPos();
		float push = weightA * p_contact.m_Depth * 0.5f;
		moveA.m_x = push * p_contact.m_DepthDir.m_x + moveA.m_x;
		moveA.m_y = push * p_contact.m_DepthDir.m_y + moveA.m_y;
		moveA.m_z = push * p_contact.m_DepthDir.m_z + moveA.m_z;
		push = weightB * p_contact.m_Depth * -0.5f;
		moveB.m_x = push * p_contact.m_DepthDir.m_x + moveB.m_x;
		moveB.m_y = push * p_contact.m_DepthDir.m_y + moveB.m_y;
		moveB.m_z = push * p_contact.m_DepthDir.m_z + moveB.m_z;
		p_bodyA->SetPos(moveA);
		p_bodyB->SetPos(moveB);
	}
}

// FUNCTION: LEGORACERS2 0x4fc680
void cCollisionPhysics::MoveEmbeddedObject(cMobilePhysics* p_body, cCollisionInfo& p_contact)
{
	if (!(p_contact.m_Flags & 2) && p_contact.m_Normal.Dot(p_contact.m_DepthDir) >= 0.0f) {
		float bounce = -p_contact.m_RelVel.Dot(p_contact.m_DepthDir);
		bounce = EmbeddedPushFraction(bounce);
		Vector move = *p_body->GetPos();
		float push = bounce * p_contact.m_Depth;
		move.m_x = push * p_contact.m_DepthDir.m_x + move.m_x;
		move.m_y = push * p_contact.m_DepthDir.m_y + move.m_y;
		move.m_z = push * p_contact.m_DepthDir.m_z + move.m_z;
		p_body->SetPos(move);
	}
}
