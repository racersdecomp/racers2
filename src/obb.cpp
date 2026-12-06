// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x53751c
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "collisionbody.h"
#include "mathmacros.h"
#include "collisiongrid.h"
#include "hullhits.h"
#include "hullmodel.h"

#include "maths.h"

#include <math.h>

// Compilation unit 0x5052f0 - 0x507300: the oriented box (scOBox: centre, three axes, three
// half extents; 15 floats) and its tests. Starts with the maths.h initialiser pair (0x5052e0 /
// 0x5052f0). Contacts are appended to the contact buffer *pCollisionManager (at most 256).
//
// The geometry is written over the raw float layout as in the original:
//   f[0..2] centre, f[3..5] axis 0, f[6..8] axis 1, f[9..11] axis 2, f[12..14] half extents.

// Absolute value through the sign bit (the original passes the float through a stack slot).
inline float FUN_inline_Abs(float p_value)
{
	*(int*) &p_value &= 0x7fffffff;
	return p_value;
}

// Absolute value through an unsigned copy of the bits, the result in its own variable (the original copies the
// value to a stack slot, masks a register copy and stores it elsewhere: `mov r,[t]; and r,0x7fffffff; mov [c],r`;
// the in-place form above makes 0x7fffffff a register constant). Used by 0x505ae0, 0x5066f0 and the extents.
static inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

void FUN_00507120(Vector* p_dst, Vector p_v);
void FUN_00507170(Vector* p_dst, Vector p_v);

// FUNCTION: LEGORACERS2 0x505300
scOBox::scOBox()
{
	Vector zeroA;
	zeroA.FUN_inline_Set(0, 0, 0);
	m_centre = zeroA;
	Vector zeroB;
	zeroB.FUN_inline_Set(0, 0, 0);
	m_half = zeroB;
}

static inline float FUN_inline_BoxDot(const Vector& p_a, const Vector& p_b)
{
	return p_a.m_x * p_b.m_x + p_a.m_y * p_b.m_y + p_a.m_z * p_b.m_z;
}

// FUNCTION: LEGORACERS2 0x505370
void scOBox::FUN_00505370(float* p_dir, float* p_out)
{
	Vector* dir = (Vector*) p_dir;
	float proj0 = FUN_inline_BoxDot(*dir, m_axis[0]);
	float proj1 = FUN_inline_BoxDot(*dir, m_axis[1]);
	float proj2 = FUN_inline_BoxDot(*dir, m_axis[2]);

	if (proj0 < -0.05f) {
		proj0 = m_half.m_x;
	}
	else if (proj0 > 0.05f) {
		proj0 = -m_half.m_x;
	}
	else {
		proj0 = 0.0f;
	}
	if (proj1 < -0.05f) {
		proj1 = m_half.m_y;
	}
	else if (proj1 > 0.05f) {
		proj1 = -m_half.m_y;
	}
	else {
		proj1 = 0.0f;
	}
	if (proj2 < -0.05f) {
		proj2 = m_half.m_z;
	}
	else if (proj2 > 0.05f) {
		proj2 = -m_half.m_z;
	}
	else {
		proj2 = 0.0f;
	}

	Vector* out = (Vector*) p_out;
	*out = m_centre;
	out->m_x = proj0 * m_axis[0].m_x + out->m_x;
	out->m_y = proj0 * m_axis[0].m_y + out->m_y;
	out->m_z = proj0 * m_axis[0].m_z + out->m_z;
	out->m_x = proj1 * m_axis[1].m_x + out->m_x;
	out->m_y = proj1 * m_axis[1].m_y + out->m_y;
	out->m_z = proj1 * m_axis[1].m_z + out->m_z;
	out->m_x = proj2 * m_axis[2].m_x + out->m_x;
	out->m_y = proj2 * m_axis[2].m_y + out->m_y;
	out->m_z = proj2 * m_axis[2].m_z + out->m_z;
}

// FUNCTION: LEGORACERS2 0x5054d0
void scOBox::FindMax(float* p_dir, float* p_out) const
{
	Vector* dir = (Vector*) p_dir;
	float proj0 = FUN_inline_BoxDot(*dir, m_axis[0]);
	float proj1 = FUN_inline_BoxDot(*dir, m_axis[1]);
	float proj2 = FUN_inline_BoxDot(*dir, m_axis[2]);

	if (proj0 < -0.05f) {
		proj0 = -m_half.m_x;
	}
	else if (proj0 > 0.05f) {
		proj0 = m_half.m_x;
	}
	else {
		proj0 = 0.0f;
	}
	if (proj1 < -0.05f) {
		proj1 = -m_half.m_y;
	}
	else if (proj1 > 0.05f) {
		proj1 = m_half.m_y;
	}
	else {
		proj1 = 0.0f;
	}
	if (proj2 < -0.05f) {
		proj2 = -m_half.m_z;
	}
	else if (proj2 > 0.05f) {
		proj2 = m_half.m_z;
	}
	else {
		proj2 = 0.0f;
	}

	Vector* out = (Vector*) p_out;
	*out = m_centre;
	out->m_x = proj0 * m_axis[0].m_x + out->m_x;
	out->m_y = proj0 * m_axis[0].m_y + out->m_y;
	out->m_z = proj0 * m_axis[0].m_z + out->m_z;
	out->m_x = proj1 * m_axis[1].m_x + out->m_x;
	out->m_y = proj1 * m_axis[1].m_y + out->m_y;
	out->m_z = proj1 * m_axis[1].m_z + out->m_z;
	out->m_x = proj2 * m_axis[2].m_x + out->m_x;
	out->m_y = proj2 * m_axis[2].m_y + out->m_y;
	out->m_z = proj2 * m_axis[2].m_z + out->m_z;
}

// The sign bit of a float (the original passes the float through a stack slot).
inline unsigned int FUN_inline_SignBit(float p_value)
{
	return *(unsigned int*) &p_value & 0x80000000;
}

// Keeps the contact just written to the buffer (the count saturates at 0xff).
static inline void FUN_inline_CountContact(scCollisionManager* p_manager)
{
	if (p_manager->m_count < 0xff) {
		p_manager->m_count++;
	}
}

// FUNCTION: LEGORACERS2 0x505630
int scOBox::FUN_00505630(float* p_sphere, int p_flag)
{
	float* f = (float*) this;
	float radius = p_sphere[3];
	Vector rel = *(Vector*) p_sphere;
	float* half = &f[12];
	float pen[3];
	float dist[3];
	unsigned int mask = 0;
	int i;

	rel.m_x = rel.m_x - f[0];
	rel.m_y = rel.m_y - f[1];
	rel.m_z = rel.m_z - f[2];

	for (i = 0; i < 3; i++) {
		Vector* ax = &m_axis[i];
		float d = (rel.m_z * ax->m_z + rel.m_x * ax->m_x) + rel.m_y * ax->m_y;
		dist[i] = d;
		float a = FUN_inline_AbsBits(d);
		pen[i] = radius + half[i] - a;
		if (pen[i] < 0.0f) {
			return 0;
		}
		mask |= a < half[i] ? 0 : 1 << i;
	}

	sContact* c = &pCollisionManager->m_contacts[pCollisionManager->m_count];
	switch (mask) {
	case 0: {
		// inside the box: push out along the axis of least penetration
		float least = pen[0];
		mask = 1;
		if (pen[1] < pen[0]) {
			least = pen[1];
			mask = 2;
		}
		if (pen[2] < least) {
			mask = 4;
		}
	}
	case 1:
	case 2:
	case 4: {
		int axis = mask == 1 ? 0 : (mask != 2) + 1;
		int k = axis * 3;
		float sgn;
		if (rel.m_z * f[k + 5] + rel.m_y * f[k + 4] + rel.m_x * f[k + 3] > 0.0f) {
			sgn = -1.0f;
		}
		else {
			sgn = 1.0f;
		}
		float* depth = &pen[axis];
		c->m_unk0x24 = *depth;
		Vector* n0 = &c->m_unk0x0c;
		*n0 = *(Vector*) &f[k + 3];
		Vector* n1 = &c->m_unk0x18;
		n0->m_x = sgn * n0->m_x;
		n0->m_y = sgn * n0->m_y;
		n0->m_z = sgn * n0->m_z;
		*n1 = *n0;
		c->m_unk0x00 = *(Vector*) p_sphere;
		c->m_unk0x4a &= 0xfffd;
		float r = radius - *depth;
		c->m_unk0x00.m_x = r * n0->m_x + c->m_unk0x00.m_x;
		c->m_unk0x00.m_y = r * n0->m_y + c->m_unk0x00.m_y;
		c->m_unk0x00.m_z = r * n0->m_z + c->m_unk0x00.m_z;
		if (p_flag != 0) {
			float d = c->m_unk0x24;
			c->m_unk0x00.m_x = d * n1->m_x + c->m_unk0x00.m_x;
			c->m_unk0x00.m_y = d * n1->m_y + c->m_unk0x00.m_y;
			c->m_unk0x00.m_z = d * n1->m_z + c->m_unk0x00.m_z;
			n0->m_x = n0->m_x * -1.0f;
			n0->m_y = n0->m_y * -1.0f;
			n0->m_z = n0->m_z * -1.0f;
			c->m_unk0x18 = c->m_unk0x0c;
		}
		break;
	}
	case 3:
	case 5:
	case 6:
	case 7: {
		// outside an edge or a corner: push out along the offset from the nearest point
		float vx = 0.0f;
		rel.m_y = 0.0f;
		rel.m_z = 0.0f;
		if (mask & 1) {
			float s = FUN_inline_SignBit(dist[0]) ? radius - pen[0] : -(radius - pen[0]);
			vx = s * f[3];
			rel.m_y = s * f[4];
			rel.m_z = s * f[5];
		}
		if (mask & 2) {
			float s = FUN_inline_SignBit(dist[1]) ? radius - pen[1] : -(radius - pen[1]);
			vx = s * f[6] + vx;
			rel.m_y = s * f[7] + rel.m_y;
			rel.m_z = s * f[8] + rel.m_z;
		}
		if (mask & 4) {
			float s = FUN_inline_SignBit(dist[2]) ? radius - pen[2] : -(radius - pen[2]);
			vx = s * f[9] + vx;
			rel.m_y = s * f[10] + rel.m_y;
			rel.m_z = s * f[11] + rel.m_z;
		}
		float lenSq = (rel.m_z * rel.m_z + rel.m_y * rel.m_y) + vx * vx;
		if (lenSq > p_sphere[4]) {
			return 0;
		}
		float len = sqrtf(lenSq);
		float inv = 1.0f / len;
		rel.m_x = inv * vx;
		float y = rel.m_y; // match-only: y / z locals give the original's operand order (X3)
		rel.m_y = y * inv;
		float z = rel.m_z;
		rel.m_z = z * inv;
		Vector* n0 = &c->m_unk0x0c;
		*n0 = rel;
		float depth = radius - len;
		c->m_unk0x24 = depth;
		Vector* n1 = &c->m_unk0x18;
		*n1 = rel;
		c->m_unk0x00 = *(Vector*) p_sphere;
		float r = radius;
		r -= depth;
		c->m_unk0x00.m_x = r * n1->m_x + c->m_unk0x00.m_x;
		c->m_unk0x00.m_y = r * n1->m_y + c->m_unk0x00.m_y;
		c->m_unk0x00.m_z = r * n1->m_z + c->m_unk0x00.m_z;
		c->m_unk0x4a &= 0xfffd;
		if (p_flag != 0) {
			c->m_unk0x00.m_x = depth * n1->m_x + c->m_unk0x00.m_x;
			c->m_unk0x00.m_y = depth * n1->m_y + c->m_unk0x00.m_y;
			c->m_unk0x00.m_z = depth * n1->m_z + c->m_unk0x00.m_z;
			n0->m_x = n0->m_x * -1.0f;
			n0->m_y = n0->m_y * -1.0f;
			n0->m_z = n0->m_z * -1.0f;
			c->m_unk0x18 = c->m_unk0x0c;
		}
		break;
	}
	default:
		return 0;
	}

	FUN_inline_CountContact(pCollisionManager);
	return 1;
}

// FUNCTION: LEGORACERS2 0x505ae0
int scOBox::Overlap(scOBox* p_other, Vector* p_rel, Vector* p_axes, float* p_depths)
{
	*p_rel = p_other->m_centre;
	p_rel->m_x = p_rel->m_x - m_centre.m_x;
	p_rel->m_y = p_rel->m_y - m_centre.m_y;
	Vector* A = m_axis;
	Vector* B = p_other->m_axis;

	// rt6: every float chain below is written with the original's grouping (read from its x87 code; it was the
	// race culprit at frame 30: VC6 regrouped the unparenthesised chains). Dots are (z*z' + y*y') + x*x'.
	// absolute dot products of A's axes with B's axes: cNM = |A_n . B_m|
	float c00 = FUN_inline_AbsBits(((A[0].m_z * B[0].m_z) + (A[0].m_y * B[0].m_y)) + (B[0].m_x * A[0].m_x));
	Vector* b1 = &B[1];
	p_rel->m_z = p_rel->m_z - m_centre.m_z;
	float b1y = b1->m_y; // match-only (names the load c2 otherwise keeps in the dot)
	float c01 = FUN_inline_AbsBits(((b1->m_z * A[0].m_z) + (b1y * A[0].m_y)) + (b1->m_x * A[0].m_x));
	Vector* b2 = &B[2];
	float c02 = FUN_inline_AbsBits(((b2->m_z * A[0].m_z) + (b2->m_y * A[0].m_y)) + (A[0].m_x * b2->m_x));
	*p_axes = A[0];
	*p_depths = ((((c02 * p_other->m_half.m_z) + (c01 * p_other->m_half.m_y)) + (c00 * p_other->m_half.m_x)) + m_half.m_x) -
			FUN_inline_AbsBits(((p_axes->m_z * p_rel->m_z) + (p_axes->m_y * p_rel->m_y)) + (p_rel->m_x * p_axes->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	Vector* a1 = &A[1];
	float c10 = FUN_inline_AbsBits(((a1->m_z * B[0].m_z) + (a1->m_y * B[0].m_y)) + (B[0].m_x * a1->m_x));
	float c11 = FUN_inline_AbsBits(((a1->m_z * b1->m_z) + (a1->m_y * b1->m_y)) + (a1->m_x * b1->m_x));
	float c12 = FUN_inline_AbsBits(((a1->m_z * b2->m_z) + (a1->m_y * b2->m_y)) + (b2->m_x * a1->m_x));
	*p_axes = *a1;
	*p_depths = ((((c12 * p_other->m_half.m_z) + (c11 * p_other->m_half.m_y)) + (c10 * p_other->m_half.m_x)) + m_half.m_y) -
			FUN_inline_AbsBits(((p_axes->m_z * p_rel->m_z) + (p_axes->m_y * p_rel->m_y)) + (p_rel->m_x * p_axes->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	Vector* a2 = &A[2];
	float c20 = FUN_inline_AbsBits(((a2->m_z * B[0].m_z) + (a2->m_y * B[0].m_y)) + (B[0].m_x * a2->m_x));
	float c21 = FUN_inline_AbsBits(((a2->m_z * b1->m_z) + (a2->m_y * b1->m_y)) + (a2->m_x * b1->m_x));
	float c22 = FUN_inline_AbsBits(((a2->m_z * b2->m_z) + (a2->m_y * b2->m_y)) + (a2->m_x * b2->m_x));
	*p_axes = *a2;
	*p_depths = ((((c22 * p_other->m_half.m_z) + (c21 * p_other->m_half.m_y)) + (c20 * p_other->m_half.m_x)) + m_half.m_z) -
			FUN_inline_AbsBits(((p_axes->m_z * p_rel->m_z) + (p_axes->m_y * p_rel->m_y)) + (p_rel->m_x * p_axes->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	*p_axes = B[0];
	*p_depths = ((((c00 * m_half.m_x) + (c20 * m_half.m_z)) + (c10 * m_half.m_y)) + p_other->m_half.m_x) -
			FUN_inline_AbsBits(((p_axes->m_z * p_rel->m_z) + (p_axes->m_y * p_rel->m_y)) + (p_rel->m_x * p_axes->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	*p_axes = *b1;
	*p_depths = ((((c01 * m_half.m_x) + (c21 * m_half.m_z)) + (c11 * m_half.m_y)) + p_other->m_half.m_y) -
			FUN_inline_AbsBits(((p_axes->m_z * p_rel->m_z) + (p_axes->m_y * p_rel->m_y)) + (p_rel->m_x * p_axes->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	*p_axes = *b2;
	*p_depths = ((((c02 * m_half.m_x) + (c22 * m_half.m_z)) + (c12 * m_half.m_y)) + p_other->m_half.m_z) -
			FUN_inline_AbsBits(((p_axes->m_z * p_rel->m_z) + (p_axes->m_y * p_rel->m_y)) + (p_rel->m_x * p_axes->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	// cross products A_i x B_j

	p_axes->FUN_inline_Cross(B[0], A[0]);
	*p_depths = (((c01 * p_other->m_half.m_z) + (c02 * p_other->m_half.m_y)) + ((c10 * m_half.m_z) + (c20 * m_half.m_y))) -
			FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_rel->m_z * p_axes->m_z)) + (p_axes->m_x * p_rel->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->FUN_inline_Cross(B[0], *a1);
	*p_depths = (((c11 * p_other->m_half.m_z) + (c12 * p_other->m_half.m_y)) + ((c20 * m_half.m_x) + (c00 * m_half.m_z))) -
			FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_rel->m_z * p_axes->m_z)) + (p_axes->m_x * p_rel->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->FUN_inline_Cross(B[0], A[2]);
	*p_depths = (((c10 * m_half.m_x) + (c00 * m_half.m_y)) + ((c21 * p_other->m_half.m_z) + (c22 * p_other->m_half.m_y))) -
			FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_rel->m_z * p_axes->m_z)) + (p_axes->m_x * p_rel->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->FUN_inline_Cross(*b1, A[0]);
	*p_depths = (((c00 * p_other->m_half.m_z) + (c02 * p_other->m_half.m_x)) + ((c11 * m_half.m_z) + (c21 * m_half.m_y))) -
			FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_rel->m_z * p_axes->m_z)) + (p_axes->m_x * p_rel->m_x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->FUN_inline_Cross(B[1], *a1);
	*p_depths = (((c10 * p_other->m_half.m_z) + (c12 * p_other->m_half.m_x)) + ((c21 * m_half.m_x) + (c01 * m_half.m_z))) -
			 FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_axes->m_x * p_rel->m_x)) + (p_rel->m_z * p_axes->m_z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->FUN_inline_Cross(*b1, *a2);
	*p_depths = (((c11 * m_half.m_x) + (c01 * m_half.m_y)) + ((c20 * p_other->m_half.m_z) + (c22 * p_other->m_half.m_x))) -
			 FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_axes->m_x * p_rel->m_x)) + (p_rel->m_z * p_axes->m_z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->FUN_inline_Cross(B[2], A[0]);
	float hx = p_other->m_half.m_x; // match-only (names the load, ilsolve E3)
	*p_depths = (((c01 * hx) + (c00 * p_other->m_half.m_y)) + ((c12 * m_half.m_z) + (c22 * m_half.m_y))) -
			 FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_axes->m_x * p_rel->m_x)) + (p_rel->m_z * p_axes->m_z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->FUN_inline_Cross(*b2, *a1);
	*p_depths = (((c22 * m_half.m_x) + (c02 * m_half.m_z)) + ((c10 * p_other->m_half.m_y) + (c11 * p_other->m_half.m_x))) -
			 FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_axes->m_x * p_rel->m_x)) + (p_rel->m_z * p_axes->m_z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->FUN_inline_Cross(*b2, A[2]);
	*p_depths = (((c12 * m_half.m_x) + (c02 * m_half.m_y)) + ((c20 * p_other->m_half.m_y) + (c21 * p_other->m_half.m_x))) -
			 FUN_inline_AbsBits(((p_axes->m_y * p_rel->m_y) + (p_axes->m_x * p_rel->m_x)) + (p_rel->m_z * p_axes->m_z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x506580
int scOBox::FindMinBoxOverlap(scOBox* p_other, float* p_rel, float* p_axis, float* p_depth, int* p_index)
{
	float axes[45];
	float depths[15];
	float scale;
	int i;
	float* d;
	float* v;

	if (Overlap(p_other, (Vector*) p_rel, (Vector*) axes, depths) == 0) {
		return 0;
	}

	scale = 1.0f;
	*p_depth = 1e6f;
	for (i = 0, d = depths, v = axes; i < 15; i++, v += 3, d++) {
		float z = v[2];
		float y = v[1];
		float x = v[0];
		float lenSq = ((x * x) + (z * z)) + (y * y); // rt6: the original's grouping (race culprit)
		if (lenSq >= 1e-7f) {
			float len = sqrtf(lenSq);
			*d = *d / len;
			if (*d < *p_depth) {
				*p_depth = *d;
				*p_index = i;
				scale = len;
			}
		}
	}
	scale = RECIP(scale);     // match-only DOUBLE-PAREN: macro guess (RECIP = (1.0f / (x)), outer op_59 fp-pseudo)
	i = *p_index;
	*(Vector*) p_axis = *(Vector*) &axes[i * 3];
	p_axis[0] = scale * p_axis[0];
	p_axis[1] = scale * p_axis[1];
	p_axis[2] = scale * p_axis[2];
	if (((p_axis[2] * p_rel[2]) + (p_axis[1] * p_rel[1])) + (p_axis[0] * p_rel[0]) > 0.0f) {
		p_axis[0] = p_axis[0] * -1.0f;
		p_axis[1] = p_axis[1] * -1.0f;
		p_axis[2] = p_axis[2] * -1.0f;
	}
	return 1;
}

// p_out += p_v * p_s (csx2: the second use of m_axis[ib] in 0x5066f0 keeps ib at its definition)
static inline void FUN_inline_AddScaled(Vector& p_out, const Vector& p_v, float p_s)
{
	p_out.m_x = p_s * p_v.m_x + p_out.m_x;
	p_out.m_y = p_s * p_v.m_y + p_out.m_y;
	p_out.m_z = p_s * p_v.m_z + p_out.m_z;
}

// FUNCTION: LEGORACERS2 0x5066f0
int scOBox::Intersect(scOBox* p_other)
{
	Vector rel;
	Vector axis;
	float depth;
	int index;
	Vector* n;

	if (FindMinBoxOverlap(p_other, (float*) &rel, (float*) &axis, &depth, &index) == 0) {
		return 0;
	}

	sContact* c = &pCollisionManager->m_contacts[pCollisionManager->m_count];
	switch (index) {
	case 0:
	case 1:
	case 2: {
		p_other->FindMax((float*) &axis, (float*) c);
		c->m_unk0x4a &= 0xfffd;
		n = &c->m_unk0x0c;
		*n = axis;
		c->m_unk0x18 = axis;
		c->m_unk0x24 = depth;
		float d = -depth;
		c->m_unk0x00.m_x = d * n->m_x + c->m_unk0x00.m_x;
		c->m_unk0x00.m_y = d * n->m_y + c->m_unk0x00.m_y;
		c->m_unk0x00.m_z = d * n->m_z + c->m_unk0x00.m_z;
		break;
	}
	case 3:
	case 4:
	case 5:
		FUN_00505370((float*) &axis, (float*) c);
		c->m_unk0x4a &= 0xfffd;
		c->m_unk0x0c = axis;
		c->m_unk0x18 = axis;
		c->m_unk0x24 = depth;
		break;
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
	case 13:
	case 14: {
		int k = index - 6;
		int ia = k / 3;
		int ib = k - ia * 3;
		c->m_unk0x4a &= 0xfffd;
		n = &c->m_unk0x0c;
		Vector pA;
		Vector pB;

		*n = axis;
		c->m_unk0x18 = axis;
		c->m_unk0x24 = depth;
		FUN_00505370((float*) n, (float*) &pA);
		p_other->FindMax((float*) n, (float*) &pB);
		// idx1 (IDX-FOLD): base-pointer locals with each element read spelled `axes[i].f` keep the member offset as a
		// displacement (`lea r,[i+i*2]; [p+r*4+0x10]`); a named element pointer `&m_axis[i]` folds it into the index.
		// Both locals declared together: the cross product's fmul operand order (X16 temp ids) follows.
		Vector* oaxes = p_other->m_axis;
		Vector* axes = m_axis;
		float cx = oaxes[ia].m_y * n->m_x - oaxes[ia].m_x * n->m_y;
		float ny = n->m_y;
		float cy = ny * oaxes[ia].m_z - oaxes[ia].m_y * n->m_z;
		float cz = oaxes[ia].m_x * n->m_z - oaxes[ia].m_z * n->m_x;
		float ez = cx * axes[ib].m_z;
		float denom = cy * axes[ib].m_x + (ez + cz * axes[ib].m_y);
		if (FUN_inline_AbsBits(denom) < 1e-7f) {
			return 0;
		}
		c->m_unk0x00 = pA;
		// rt6: the original's grouping (z + y) + x on both sides
		float by = pB.m_y * cz;
		float ay = pA.m_y * cz;
		// match-only DOUBLE-PAREN: macro guess (FSUB around both projected dot sums gives 2 layers on each dot)
		float t = FSUB((((pB.m_z * cx) + by) + (pB.m_x * cy)), (((pA.m_z * cx) + ay) + (pA.m_x * cy))) / denom;
		FUN_inline_AddScaled(c->m_unk0x00, axes[ib], t);
		FUN_inline_CountContact(pCollisionManager);
		return 1;
	}
	default:
		return 1;
	}
	FUN_inline_CountContact(pCollisionManager);
	return 1;
}

// FUNCTION: LEGORACERS2 0x5069e0
void sUnk0x5069e0Obj::GetBoundingSphere(sUnk0x4faea0Arg* p_out)
{
	float* src = (float*) this;
	float* dst = (float*) p_out;
	*(Vector*) dst = *(Vector*) src;
	dst[3] = sqrtf(src[14] * src[14] + src[13] * src[13] + src[12] * src[12]);
}

// 0x506a30 / 0x506b90: the extent sums are UNPARENTHESISED on purpose. VC6 regroups them to the original's
// (a0 + a2) + a1 only in this spelling (member access, no `float* f` view; explicit parentheses put the three
// Abs expansions in the wrong order). The grouping is behaviour: after ANY change to these two functions or to
// FUN_inline_AbsBits run tools/fporder.py 0x506a30 0x506b90 (must report 0 only-in-orig / 0 only-in-ours).
// FUNCTION: LEGORACERS2 0x506a30
Vector* scOBox::FUN_00506a30(Vector* p_out)
{
	Vector extent;
	extent.m_x = FUN_inline_AbsBits(m_axis[0].m_x) * m_half.m_x + FUN_inline_AbsBits(m_axis[1].m_x) * m_half.m_y + FUN_inline_AbsBits(m_axis[2].m_x) * m_half.m_z;
	extent.m_y = FUN_inline_AbsBits(m_axis[0].m_y) * m_half.m_x + FUN_inline_AbsBits(m_axis[1].m_y) * m_half.m_y + FUN_inline_AbsBits(m_axis[2].m_y) * m_half.m_z;
	extent.m_z = FUN_inline_AbsBits(m_axis[0].m_z) * m_half.m_x + FUN_inline_AbsBits(m_axis[1].m_z) * m_half.m_y + FUN_inline_AbsBits(m_axis[2].m_z) * m_half.m_z;
	Vector corner = m_centre;
	corner -= extent;
	*p_out = corner;
	return p_out;
}

// FUNCTION: LEGORACERS2 0x506b90
Vector* scOBox::FUN_00506b90(Vector* p_out)
{
	Vector extent;
	extent.m_x = FUN_inline_AbsBits(m_axis[0].m_x) * m_half.m_x + FUN_inline_AbsBits(m_axis[1].m_x) * m_half.m_y + FUN_inline_AbsBits(m_axis[2].m_x) * m_half.m_z;
	extent.m_y = FUN_inline_AbsBits(m_axis[0].m_y) * m_half.m_x + FUN_inline_AbsBits(m_axis[1].m_y) * m_half.m_y + FUN_inline_AbsBits(m_axis[2].m_y) * m_half.m_z;
	extent.m_z = FUN_inline_AbsBits(m_axis[0].m_z) * m_half.m_x + FUN_inline_AbsBits(m_axis[1].m_z) * m_half.m_y + FUN_inline_AbsBits(m_axis[2].m_z) * m_half.m_z;
	Vector corner = m_centre;
	corner += extent;
	*p_out = corner;
	return p_out;
}

// FUNCTION: LEGORACERS2 0x506cf0
float scOBox::FindCollisionDepth(const Vector& p_origin, const Vector& p_dir) const
{
	const Vector* origin = &p_origin;
	const Vector* dir = &p_dir;
	const float* half = &m_half.m_x;
	const Vector* axis = m_axis;
	float best = 1e7f;
	int found = 0;
	int i;

	// rt6: every chain is written with the original's grouping
	for (i = 3; i != 0; i--) {
		Vector n = *axis;
		float nx = n.m_x * dir->m_x;
		float ny = n.m_y * dir->m_y;
		if (((n.m_z * dir->m_z) + nx) + ny > 0.0f) {
			n *= -1.0f;
		}
		Vector rel = *origin;
		rel -= m_centre;
		float dn = ((n.m_z * dir->m_z) + (n.m_x * dir->m_x)) + (n.m_y * dir->m_y);
		if (dn <= -1e-6f) {
			float hit = (-*half - rel.FUN_inline_Dot(n)) / dn;
			if (hit < best) {
				best = hit;
				found = 1;
			}
		}
		half++;
		axis++;
	}
	if (!found) {
		return 0.0f;
	}
	if (best < 0.0f) {
		return 0.0f;
	}
	return best;
}

// FUNCTION: LEGORACERS2 0x506e60
void scOBox::BuildBoundingBox(int p_list, int p_count, int p_min, int p_d)
{
	Vector* pmin = (Vector*) p_min;
	Vector* pmax = (Vector*) p_d;
	Vector lo;
	Vector hi;
	lo.m_x = 1e6f;
	lo.m_y = 1e6f;
	lo.m_z = 1e6f;
	hi.m_x = -1e6f;
	hi.m_y = -1e6f;
	hi.m_z = -1e6f;

	if (0 < p_count) {
		cCollisionObject** list = (cCollisionObject**) p_list;
		int count = p_count;
		do {
			if (*list != 0 && (*list)->m_model != 0) {
				scOBox box;
				Vector bmin;
				Vector bmax;
				(*list)->GetOBox(&box);
				box.FUN_00506b90(&bmax);
				box.FUN_00506a30(&bmin);
				FUN_00507120(&lo, bmin);
				FUN_00507170(&hi, bmax);
			}
			list++;
			count--;
		} while (count != 0);
		if (lo.m_x <= hi.m_x && lo.m_y <= hi.m_y && lo.m_z <= hi.m_z) {
			goto haveBounds;
		}
	}
	{
		Vector dflt;
		dflt.FUN_inline_Set(-0.1f, -0.1f, -0.1f);
		lo = dflt;
	}
	{
		Vector dflt;
		dflt.FUN_inline_Set(0.1f, 0.1f, 0.1f);
		hi = dflt;
	}
haveBounds:
	if (pmin != 0) {
		if (lo.m_x < pmin->m_x) {
			lo.m_x = pmin->m_x;
		}
		if (lo.m_y < pmin->m_y) {
			lo.m_y = pmin->m_y;
		}
		if (lo.m_z < pmin->m_z) {
			lo.m_z = pmin->m_z;
		}
	}
	if (pmax != 0) {
		// the original compares hi first (fld hi / fcomp max / test 0x41): a NaN keeps hi
		if (hi.m_x > pmax->m_x) {
			hi.m_x = pmax->m_x;
		}
		if (hi.m_y > pmax->m_y) {
			hi.m_y = pmax->m_y;
		}
		if (hi.m_z > pmax->m_z) {
			hi.m_z = pmax->m_z;
		}
	}
	m_centre = hi;
	m_half = hi;
	m_centre.m_x = (lo.m_x + m_centre.m_x) * 0.5f;
	m_centre.m_y = (lo.m_y + m_centre.m_y) * 0.5f;
	m_centre.m_z = (lo.m_z + m_centre.m_z) * 0.5f;
	m_half -= lo;
	m_half *= 0.5f;

	float* f = (float*) this;
	unsigned int col = 0;
	unsigned int row = 0;
	unsigned int base = 0;
	do {
		col = 0;
		do {
			if (row == col) {
				f[base + col + 3] = 1.0f;
			}
			else {
				f[base + col + 3] = 0.0f;
			}
			col++;
		} while (col < 3);
		base += 3;
		row++;
	} while (base < 9);
}

// FUNCTION: LEGORACERS2 0x507120
void FUN_00507120(Vector* p_dst, Vector p_v)
{
	if (p_v.m_x < p_dst->m_x) {
		p_dst->m_x = p_v.m_x;
	}
	if (p_v.m_y < p_dst->m_y) {
		p_dst->m_y = p_v.m_y;
	}
	if (p_v.m_z < p_dst->m_z) {
		p_dst->m_z = p_v.m_z;
	}
}

// FUNCTION: LEGORACERS2 0x507170
void FUN_00507170(Vector* p_dst, Vector p_v)
{
	if (p_v.m_x > p_dst->m_x) {
		p_dst->m_x = p_v.m_x;
	}
	if (p_v.m_y > p_dst->m_y) {
		p_dst->m_y = p_v.m_y;
	}
	if (p_v.m_z > p_dst->m_z) {
		p_dst->m_z = p_v.m_z;
	}
}

// Length from three by-value floats (the original loads z, y, x onto the FPU and keeps the root
// unrounded for the reciprocal).
inline float FUN_inline_Len3(float p_x, float p_y, float p_z)
{
	return (float) sqrt(p_x * p_x + p_y * p_y + p_z * p_z);
}

// FUNCTION: LEGORACERS2 0x5071c0
int sUnk0x5071c0::ComputeDepthAndNormal(scOBox* p_box, sContact* p_out)
{
	if (p_box == 0) {
		return 0;
	}

	if (m_d != 0 && m_c != 0) {
		p_out->m_unk0x0c = m_c->m_normal;
		p_out->m_unk0x0c += m_d->m_normal;
	}
	else {
		p_out->m_unk0x0c = m_a->m_unk0x0c;
		p_out->m_unk0x0c += m_b->m_unk0x0c;
	}
	float len = (float) sqrt(p_out->m_unk0x0c.FUN_inline_LengthSq());
	if (len < 1e-4f) {
		return 0;
	}
	p_out->m_unk0x0c *= 1.0f / len;
	p_out->m_unk0x0c *= -1.0f;
	p_out->m_unk0x18 = p_out->m_unk0x0c;
	p_out->m_unk0x24 = p_box->FindCollisionDepth(p_out->m_unk0x00, p_out->m_unk0x0c);
	return 1;
}
