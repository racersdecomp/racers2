#include "speedconv.h"
#include "contactresponse.h"

#include "maths.h"

// Compilation unit 0x4fc030 - 0x4fc750 (0x4fc050 and 0x4fc1f0 are not decompiled yet). Starts with
// the compiler-generated initialiser of this unit's DOUBLE_PI (0x6f99cc) at 0x4fc030 / 0x4fc040.

// GLOBAL: LEGORACERS2 0x533b9c
const float g_unk0x533b9c = 0.06666667f;

// GLOBAL: LEGORACERS2 0x537234
const float g_unk0x537234 = 0.39999998f; // 0x3ecccccc

struct sVec3Zero : public Vector {
	sVec3Zero()
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_z = 0.0f;
	}
};

// Cross product helper 0x4d5be0 (this = a x b), defined in occlusion.cpp.
struct sVec3Cross : public Vector {
	sVec3Cross* FUN_004d5be0(const Vector* p_a, const Vector* p_b);
};

// The unit's inline vector helpers. The cross product by value stores z, x, y; the dot product sums
// ((z + y) + x); FUN_inline_Cross is the inline twin of 0x4d5be0 (which the original calls once its
// inline budget is spent).
struct sImpulseVec : public Vector {
	float FUN_inline_Dot(const Vector& p_other) const
	{
		return (m_z * p_other.m_z + m_y * p_other.m_y) + m_x * p_other.m_x;
	}
	void FUN_inline_Cross(const Vector* p_a, const Vector* p_b)
	{
		float x = p_a->m_y * p_b->m_z - p_a->m_z * p_b->m_y;
		float y = p_a->m_z * p_b->m_x - p_a->m_x * p_b->m_z;
		m_z = p_a->m_x * p_b->m_y - p_a->m_y * p_b->m_x;
		m_x = x;
		m_y = y;
	}
};

static inline sImpulseVec FUN_inline_CrossZxy(const Vector& p_a, const Vector& p_b)
{
	// match-only: the result is cleared first, in member order (dead stores). c2 numbers the result's
	// pieces at their first reference, so z gets the highest id and its product leads the caller's dot
	// (X87-DOT-AFTER-CROSS: `fxch st2; fmul n.z; fxch st2; fmul n.y`).
	sImpulseVec r;
	r.m_x = 0.0f;
	r.m_y = 0.0f;
	r.m_z = 0.0f;
	r.m_z = p_a.m_x * p_b.m_y - p_a.m_y * p_b.m_x;
	r.m_x = p_a.m_y * p_b.m_z - p_a.m_z * p_b.m_y;
	r.m_y = p_a.m_z * p_b.m_x - p_a.m_x * p_b.m_z;
	return r;
}

// The same product written into a caller's vector (0x4fc1f0 keeps ONE such vector and ONE copy of it for
// both bodies: both share stack slots with nothing else of their kind, which fixes the frame order).
// match-only DOUBLE-PAREN (uneven on purpose): each paren layer around a computed value is one scheduler
// window entry (PAREN-KEEP); the second expansion in 0x4fc1f0 straddles its first window cut, so z's layers
// land before the cut and y's after it. Measured with schedwhy --windows (dxc1): 88.48 -> 93.83.
static inline void FUN_inline_CrossZxy(sImpulseVec& p_out, const Vector& p_a, const Vector& p_b)
{
	p_out.m_z = ((((p_a.m_x * p_b.m_y) - (p_a.m_y * p_b.m_x))));
	p_out.m_x = p_a.m_y * p_b.m_z - p_a.m_z * p_b.m_y;
	p_out.m_y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
}

// Normal impulse against a fixed body: same as 0x4fc1f0 without the second body's terms
// (the caller has already multiplied the restitution at +0x10 by the other body's). Checked
// against the disassembly term by term (r x n, inertia, (I^-1 (r x n)) x r, j = k n, r x j).
// FUNCTION: LEGORACERS2 0x4fc050
void FUN_004fc050(sUnk0x4fc050Body* p_body, sUnk0x4fc050Contact* p_contact)
{
	sVec3Zero zero;
	Vector* lin = &p_body->m_unk0x14;
	*lin = zero;
	Vector* ang = &p_body->m_unk0x20;
	*ang = zero;
	sUnk0x4fc050Contact* c = p_contact;

	float dot = ((sImpulseVec*) &c->m_unk0x30)->FUN_inline_Dot(c->m_unk0x0c);
	if (dot < 0.0f) {
		float t = -((p_body->m_unk0x10 + 1.0f) * dot);
		sImpulseVec u = FUN_inline_CrossZxy(c->m_unk0x00, c->m_unk0x0c);
		u.FUN_004a4e00(*p_body->m_unk0x0c);
		float k = t / (FUN_inline_CrossZxy(u, c->m_unk0x00).FUN_inline_Dot(c->m_unk0x0c) + p_body->m_unk0x08);
		*lin = c->m_unk0x0c;
		p_body->m_unk0x14 *= k;
		((sImpulseVec*) ang)->FUN_inline_Cross(&c->m_unk0x00, lin);
	}
}

// Normal impulse between two bodies: contact point r_a = c+0x00 (relative to a), r_b = c+0x3c
// (relative to b), normal n = c+0x0c, relative velocity v = c+0x30. If approaching (n.v < 0):
// j = n * -(1 + e_a e_b)(n.v) / (inv_a + inv_b + n.((I_a^-1 (r_a x n)) x r_a) + n.((I_b^-1 (r_b x n)) x r_b));
// a gets +j and r_a x j, b gets -j and -(r_b x j) (results at body+0x14 / +0x20).
// FUNCTION: LEGORACERS2 0x4fc1f0
void FUN_004fc1f0(sUnk0x4fc050Body* p_a, sUnk0x4fc050Body* p_b, sUnk0x4fc050Contact* p_contact)
{
	int fxpad0 = 0;
	sVec3Zero zero;
	Vector* linA = &p_a->m_unk0x14;
	*linA = zero;
	Vector* angA = &p_a->m_unk0x20;
	*angA = zero;
	Vector* linB = &p_b->m_unk0x14;
	*linB = zero;
	Vector* angB = &p_b->m_unk0x20;
	*angB = zero;
	sUnk0x4fc050Contact* c = p_contact;
	float dot = ((sImpulseVec*) &c->m_unk0x30)->FUN_inline_Dot(c->m_unk0x0c);
	if (dot < 0.0f) {
		float t = -((p_a->m_unk0x10 * p_b->m_unk0x10 + 1.0f) * dot);
		sImpulseVec r;
		sImpulseVec u;

		float termA;
		{
			FUN_inline_CrossZxy(r, c->m_unk0x00, c->m_unk0x0c);
			u = r;
			u.FUN_004a4e00(*p_a->m_unk0x0c);
			termA = FUN_inline_CrossZxy(u, c->m_unk0x00).FUN_inline_Dot(c->m_unk0x0c) + p_a->m_unk0x08;
		}
		Vector* rb = &c->m_unk0x3c;
		float k;
		{
			FUN_inline_CrossZxy(r, *rb, c->m_unk0x0c);
			u = r;
			u.FUN_004a4e00(*p_b->m_unk0x0c);
			k = t / ((FUN_inline_CrossZxy(u, *rb).FUN_inline_Dot(c->m_unk0x0c) + p_b->m_unk0x08) + termA);
		}

		Vector j = c->m_unk0x0c;
		j *= k;
		*linA = j;
		((sImpulseVec*) angA)->FUN_inline_Cross(&c->m_unk0x00, &j);
		*linB -= j;
		sVec3Cross rj;
		rj.FUN_004d5be0(rb, &j);
		*angB -= rj;
	}
}

// FUNCTION: LEGORACERS2 0x4fc4e0
float FUN_004fc4e0(float p_speed)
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

// Splits a unit of weight between two masses in inverse proportion.
// FUNCTION: LEGORACERS2 0x4fc530
void FUN_004fc530(float p_massA, float p_massB, float* p_outA, float* p_outB)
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
void FUN_004fc580(cUnk0x4fc580Body* p_bodyA, cUnk0x4fc580Body* p_bodyB, sUnk0x4fc580Contact* p_contact)
{
	if (!(p_contact->m_flags & 2)) {
		float weightA;
		float weightB;
		FUN_004fc530(p_bodyA->GetUnk0x120(), p_bodyB->GetUnk0x120(), &weightA, &weightB);
		Vector moveA = *p_bodyA->VTable0x14();
		Vector moveB = *p_bodyB->VTable0x14();
		float push = weightA * p_contact->m_unk0x24 * 0.5f;
		moveA.m_x = push * p_contact->m_normal.m_x + moveA.m_x;
		moveA.m_y = push * p_contact->m_normal.m_y + moveA.m_y;
		moveA.m_z = push * p_contact->m_normal.m_z + moveA.m_z;
		push = weightB * p_contact->m_unk0x24 * -0.5f;
		moveB.m_x = push * p_contact->m_normal.m_x + moveB.m_x;
		moveB.m_y = push * p_contact->m_normal.m_y + moveB.m_y;
		moveB.m_z = push * p_contact->m_normal.m_z + moveB.m_z;
		p_bodyA->VTable0x20(&moveA);
		p_bodyB->VTable0x20(&moveB);
	}
}

// Dot product summed z, y, x. Through a helper the products keep p_a as the loaded operand
// (written out, VC6 orders each product's operands canonically).
static inline float FUN_inline_DotZyx(const Vector& p_a, const Vector& p_b)
{
	return p_a.m_z * p_b.m_z + p_a.m_y * p_b.m_y + p_a.m_x * p_b.m_x;
}

// FUNCTION: LEGORACERS2 0x4fc680
void FUN_004fc680(cUnk0x4fc580Body* p_body, sUnk0x4fc580Contact* p_contact)
{
	if (!(p_contact->m_flags & 2) && FUN_inline_DotZyx(p_contact->m_normal, p_contact->m_unk0x0c) >= 0.0f) {
		float bounce = -FUN_inline_DotZyx(p_contact->m_normal, p_contact->m_unk0x30);
		bounce = FUN_004fc4e0(bounce);
		Vector move = *p_body->VTable0x14();
		float push = bounce * p_contact->m_unk0x24;
		move.m_x = push * p_contact->m_normal.m_x + move.m_x;
		move.m_y = push * p_contact->m_normal.m_y + move.m_y;
		move.m_z = push * p_contact->m_normal.m_z + move.m_z;
		p_body->VTable0x20(&move);
	}
}
