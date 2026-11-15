#include "contactresponse.h"

#include "maths.h"

// Compilation unit 0x4fc030 - 0x4fc750 (0x4fc050 and 0x4fc1f0 are not decompiled yet). Starts with
// the compiler-generated initialiser of this unit's g_twoPi (0x6f99cc) at 0x4fc030 / 0x4fc040.

// GLOBAL: LEGORACERS2 0x533b9c
const float g_unk0x533b9c = 0.06666667f;

// GLOBAL: LEGORACERS2 0x537234
const float g_unk0x537234 = 0.39999998f; // 0x3ecccccc

struct sVec3Zero : public sVec3 {
	sVec3Zero()
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_z = 0.0f;
	}
};

// Normal impulse against a fixed body: same as 0x4fc1f0 without the second body's terms
// (the caller has already multiplied the restitution at +0x10 by the other body's). Checked
// against the disassembly term by term (r x n, inertia, (I^-1 (r x n)) x r, j = k n, r x j).
// FUNCTION: LEGORACERS2 0x4fc050
void FUN_004fc050(sUnk0x4fc050Body* p_body, sUnk0x4fc050Contact* p_contact)
{
	sVec3Zero zero;
	p_body->m_unk0x14 = zero;
	p_body->m_unk0x20 = zero;
	sUnk0x4fc050Contact* c = p_contact;
	float dot = c->m_unk0x0c.m_z * c->m_unk0x30.m_z + c->m_unk0x0c.m_y * c->m_unk0x30.m_y +
				c->m_unk0x30.m_x * c->m_unk0x0c.m_x;
	if (dot < 0.0f) {
		float t = -((p_body->m_unk0x10 + 1.0f) * dot);
		float c1 = c->m_unk0x00.m_x * c->m_unk0x0c.m_y - c->m_unk0x00.m_y * c->m_unk0x0c.m_x;
		float c2 = c->m_unk0x00.m_y * c->m_unk0x0c.m_z - c->m_unk0x00.m_z * c->m_unk0x0c.m_y;
		float c3 = c->m_unk0x0c.m_x * c->m_unk0x00.m_z - c->m_unk0x0c.m_z * c->m_unk0x00.m_x;
		sVec3 u;
		u.m_x = c2;
		u.m_y = c3;
		u.m_z = c1;
		u.FUN_004a4e00(*p_body->m_unk0x0c);
		float wx = u.m_y * c->m_unk0x00.m_z - u.m_z * c->m_unk0x00.m_y;
		float wy = u.m_z * c->m_unk0x00.m_x - u.m_x * c->m_unk0x00.m_z;
		float wz = u.m_x * c->m_unk0x00.m_y - u.m_y * c->m_unk0x00.m_x;
		float k = t / (((wz * c->m_unk0x0c.m_z + wy * c->m_unk0x0c.m_y) + wx * c->m_unk0x0c.m_x) + p_body->m_unk0x08);
		p_body->m_unk0x14 = c->m_unk0x0c;
		p_body->m_unk0x14.m_x = k * p_body->m_unk0x14.m_x;
		p_body->m_unk0x14.m_y = k * p_body->m_unk0x14.m_y;
		p_body->m_unk0x14.m_z = k * p_body->m_unk0x14.m_z;
		sVec3* j = &p_body->m_unk0x14;
		float rx = c->m_unk0x00.m_y * j->m_z - c->m_unk0x00.m_z * j->m_y;
		float ry = c->m_unk0x00.m_z * j->m_x - c->m_unk0x00.m_x * j->m_z;
		float rz = j->m_y * c->m_unk0x00.m_x - c->m_unk0x00.m_y * j->m_x;
		p_body->m_unk0x20.m_x = rx;
		p_body->m_unk0x20.m_y = ry;
		p_body->m_unk0x20.m_z = rz;
	}
}

// Cross product helper 0x4d5be0 (this = a x b), defined in occlusion.cpp.
struct sVec3Cross : public sVec3 {
	sVec3Cross* FUN_004d5be0(const sVec3* p_a, const sVec3* p_b);
};

// Normal impulse between two bodies: contact point r_a = c+0x00 (relative to a), r_b = c+0x3c
// (relative to b), normal n = c+0x0c, relative velocity v = c+0x30. If approaching (n.v < 0):
// j = n * -(1 + e_a e_b)(n.v) / (inv_a + inv_b + n.((I_a^-1 (r_a x n)) x r_a) + n.((I_b^-1 (r_b x n)) x r_b));
// a gets +j and r_a x j, b gets -j and -(r_b x j) (results at body+0x14 / +0x20).
// FUNCTION: LEGORACERS2 0x4fc1f0
void FUN_004fc1f0(sUnk0x4fc050Body* p_a, sUnk0x4fc050Body* p_b, sUnk0x4fc050Contact* p_contact)
{
	sVec3Zero zero;
	p_a->m_unk0x14 = zero;
	p_a->m_unk0x20 = zero;
	p_b->m_unk0x14 = zero;
	p_b->m_unk0x20 = zero;
	sUnk0x4fc050Contact* c = p_contact;
	float dot = c->m_unk0x0c.m_z * c->m_unk0x30.m_z + c->m_unk0x0c.m_y * c->m_unk0x30.m_y +
				c->m_unk0x0c.m_x * c->m_unk0x30.m_x;
	if (dot < 0.0f) {
		float t = -((p_a->m_unk0x10 * p_b->m_unk0x10 + 1.0f) * dot);

		sVec3 u;
		float z = c->m_unk0x0c.m_y * c->m_unk0x00.m_x - c->m_unk0x0c.m_x * c->m_unk0x00.m_y;
		float x = c->m_unk0x0c.m_z * c->m_unk0x00.m_y - c->m_unk0x0c.m_y * c->m_unk0x00.m_z;
		float y = c->m_unk0x0c.m_x * c->m_unk0x00.m_z - c->m_unk0x0c.m_z * c->m_unk0x00.m_x;
		u.m_x = x;
		u.m_y = y;
		u.m_z = z;
		u.FUN_004a4e00(*p_a->m_unk0x0c);
		float wz = u.m_x * c->m_unk0x00.m_y - u.m_y * c->m_unk0x00.m_x;
		float wx = u.m_y * c->m_unk0x00.m_z - u.m_z * c->m_unk0x00.m_y;
		float wy = u.m_z * c->m_unk0x00.m_x - u.m_x * c->m_unk0x00.m_z;
		float termA = ((wz * c->m_unk0x0c.m_z + wy * c->m_unk0x0c.m_y) + wx * c->m_unk0x0c.m_x) + p_a->m_unk0x08;

		sVec3* rb = &c->m_unk0x3c;
		z = rb->m_x * c->m_unk0x0c.m_y - rb->m_y * c->m_unk0x0c.m_x;
		x = rb->m_y * c->m_unk0x0c.m_z - rb->m_z * c->m_unk0x0c.m_y;
		y = c->m_unk0x0c.m_x * rb->m_z - c->m_unk0x0c.m_z * rb->m_x;
		u.m_x = x;
		u.m_y = y;
		u.m_z = z;
		u.FUN_004a4e00(*p_b->m_unk0x0c);
		wz = u.m_x * rb->m_y - u.m_y * rb->m_x;
		wx = u.m_y * rb->m_z - u.m_z * rb->m_y;
		wy = u.m_z * rb->m_x - u.m_x * rb->m_z;
		float k = t / ((((wz * c->m_unk0x0c.m_z + wy * c->m_unk0x0c.m_y) + wx * c->m_unk0x0c.m_x) + p_b->m_unk0x08) + termA);

		sVec3 j = c->m_unk0x0c;
		j.m_x = k * j.m_x;
		j.m_y = k * j.m_y;
		j.m_z = k * j.m_z;
		p_a->m_unk0x14 = j;
		float rx = j.m_z * c->m_unk0x00.m_y - j.m_y * c->m_unk0x00.m_z;
		float ry = j.m_x * c->m_unk0x00.m_z - j.m_z * c->m_unk0x00.m_x;
		float rz = j.m_y * c->m_unk0x00.m_x - j.m_x * c->m_unk0x00.m_y;
		p_a->m_unk0x20.m_x = rx;
		p_a->m_unk0x20.m_y = ry;
		p_a->m_unk0x20.m_z = rz;

		p_b->m_unk0x14.m_x = p_b->m_unk0x14.m_x - j.m_x;
		p_b->m_unk0x14.m_y = p_b->m_unk0x14.m_y - j.m_y;
		p_b->m_unk0x14.m_z = p_b->m_unk0x14.m_z - j.m_z;
		sVec3Cross rj;
		rj.FUN_004d5be0(rb, &j);
		p_b->m_unk0x20.m_x = p_b->m_unk0x20.m_x - rj.m_x;
		p_b->m_unk0x20.m_y = p_b->m_unk0x20.m_y - rj.m_y;
		p_b->m_unk0x20.m_z = p_b->m_unk0x20.m_z - rj.m_z;
	}
}

// FUNCTION: LEGORACERS2 0x4fc4e0
float FUN_004fc4e0(float p_x)
{
	float clamped;
	if (p_x < 5.0f) {
		clamped = 5.0f;
	} else if (p_x > 20.0f) {
		clamped = 20.0f;
	} else {
		clamped = p_x;
	}

	return (clamped - 5.0f) * g_unk0x537234 * g_unk0x533b9c + 0.3f;
}

// Splits a unit of weight between two masses in inverse proportion.
// FUNCTION: LEGORACERS2 0x4fc530
void FUN_004fc530(float p_a, float p_b, float* p_outA, float* p_outB)
{
	float sum = p_a + p_b;
	if (sum < 1.0f) {
		*p_outB = 0.5f;
		*p_outA = 0.5f;
		return;
	}

	*p_outA = p_b / sum;
	*p_outB = p_a / sum;
}

// FUNCTION: LEGORACERS2 0x4fc580
void FUN_004fc580(cUnk0x4fc580Body* p_a, cUnk0x4fc580Body* p_b, sUnk0x4fc580Contact* p_contact)
{
	if (!(p_contact->m_flags & 2)) {
		float weightA;
		float weightB;
		FUN_004fc530(p_a->GetUnk0x120(), p_b->GetUnk0x120(), &weightA, &weightB);
		sVec3 moveA = *p_a->VTable0x14();
		sVec3 moveB = *p_b->VTable0x14();
		float f = weightA * p_contact->m_unk0x24 * 0.5f;
		moveA.m_x = f * p_contact->m_normal.m_x + moveA.m_x;
		moveA.m_y = f * p_contact->m_normal.m_y + moveA.m_y;
		moveA.m_z = f * p_contact->m_normal.m_z + moveA.m_z;
		f = weightB * p_contact->m_unk0x24 * -0.5f;
		moveB.m_x = f * p_contact->m_normal.m_x + moveB.m_x;
		moveB.m_y = f * p_contact->m_normal.m_y + moveB.m_y;
		moveB.m_z = f * p_contact->m_normal.m_z + moveB.m_z;
		p_a->VTable0x20(&moveA);
		p_b->VTable0x20(&moveB);
	}
}

// FUNCTION: LEGORACERS2 0x4fc680
void FUN_004fc680(cUnk0x4fc580Body* p_a, sUnk0x4fc580Contact* p_contact)
{
	if (!(p_contact->m_flags & 2) &&
		p_contact->m_unk0x0c.m_z * p_contact->m_normal.m_z + p_contact->m_unk0x0c.m_y * p_contact->m_normal.m_y +
				p_contact->m_unk0x0c.m_x * p_contact->m_normal.m_x >=
			0.0f) {
		float t = -(p_contact->m_unk0x30.m_z * p_contact->m_normal.m_z +
					p_contact->m_unk0x30.m_y * p_contact->m_normal.m_y +
					p_contact->m_unk0x30.m_x * p_contact->m_normal.m_x);
		t = FUN_004fc4e0(t);
		sVec3 move = *p_a->VTable0x14();
		float f = t * p_contact->m_unk0x24;
		move.m_x = f * p_contact->m_normal.m_x + move.m_x;
		move.m_y = f * p_contact->m_normal.m_y + move.m_y;
		move.m_z = f * p_contact->m_normal.m_z + move.m_z;
		p_a->VTable0x20(&move);
	}
}
