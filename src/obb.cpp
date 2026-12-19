#include "collisionbody.h"
#include "collisiongrid.h"
#include "hullhits.h"
#include "hullmodel.h"
#include "sphere.h"

#include "maths.h"
#include "mathmacros.h"

#include <math.h>

// Compilation unit 0x5052f0 - 0x507300: the oriented box (scOBox: centre, three axes, three
// half extents; 15 floats) and its tests. Starts with the maths.h initialiser pair (0x5052e0 /
// 0x5052f0). Contacts are appended to the contact buffer *pCollisionManager (at most 256).
//
// The members are used directly; the few places that walk floats (half extents by axis number, the nine
// axis floats in BuildBoundingBox) start from a member's address.

void FUN_00507120(Vector* p_dst, Vector p_v);
void FUN_00507170(Vector* p_dst, Vector p_v);

// FUNCTION: LEGORACERS2 0x505300
scOBox::scOBox()
{
	Vector zeroA;
	zeroA.Set(0, 0, 0);
	m_Centre = zeroA;
	Vector zeroB;
	zeroB.Set(0, 0, 0);
	m_Half = zeroB;
}

// UNSURE-NAME file-local helper (R2, restored from history: writing it out at the site does not reproduce it).
static inline float BoxDot(const Vector& p_a, const Vector& p_b) // HELPER-FIT
{
	return p_a.x * p_b.x + p_a.y * p_b.y + p_a.z * p_b.z;
}

// FUNCTION: LEGORACERS2 0x505370
void scOBox::FindMin(const Vector& p_dir, Vector* p_out) const
{
	const Vector* dir = &p_dir;
	float proj0 = BoxDot(*dir, m_Axis[0]);
	float proj1 = BoxDot(*dir, m_Axis[1]);
	float proj2 = BoxDot(*dir, m_Axis[2]);

	if (proj0 < -0.05f) {
		proj0 = m_Half.x;
	}
	else if (proj0 > 0.05f) {
		proj0 = -m_Half.x;
	}
	else {
		proj0 = 0.0f;
	}
	if (proj1 < -0.05f) {
		proj1 = m_Half.y;
	}
	else if (proj1 > 0.05f) {
		proj1 = -m_Half.y;
	}
	else {
		proj1 = 0.0f;
	}
	if (proj2 < -0.05f) {
		proj2 = m_Half.z;
	}
	else if (proj2 > 0.05f) {
		proj2 = -m_Half.z;
	}
	else {
		proj2 = 0.0f;
	}

	Vector* out = p_out;
	*out = m_Centre;
	out->x = proj0 * m_Axis[0].x + out->x;
	out->y = proj0 * m_Axis[0].y + out->y;
	out->z = proj0 * m_Axis[0].z + out->z;
	out->x = proj1 * m_Axis[1].x + out->x;
	out->y = proj1 * m_Axis[1].y + out->y;
	out->z = proj1 * m_Axis[1].z + out->z;
	out->x = proj2 * m_Axis[2].x + out->x;
	out->y = proj2 * m_Axis[2].y + out->y;
	out->z = proj2 * m_Axis[2].z + out->z;
}

// FUNCTION: LEGORACERS2 0x5054d0
void scOBox::FindMax(const Vector& p_dir, Vector* p_out) const
{
	const Vector* dir = &p_dir;
	float proj0 = BoxDot(*dir, m_Axis[0]);
	float proj1 = BoxDot(*dir, m_Axis[1]);
	float proj2 = BoxDot(*dir, m_Axis[2]);

	if (proj0 < -0.05f) {
		proj0 = -m_Half.x;
	}
	else if (proj0 > 0.05f) {
		proj0 = m_Half.x;
	}
	else {
		proj0 = 0.0f;
	}
	if (proj1 < -0.05f) {
		proj1 = -m_Half.y;
	}
	else if (proj1 > 0.05f) {
		proj1 = m_Half.y;
	}
	else {
		proj1 = 0.0f;
	}
	if (proj2 < -0.05f) {
		proj2 = -m_Half.z;
	}
	else if (proj2 > 0.05f) {
		proj2 = m_Half.z;
	}
	else {
		proj2 = 0.0f;
	}

	Vector* out = p_out;
	*out = m_Centre;
	out->x = proj0 * m_Axis[0].x + out->x;
	out->y = proj0 * m_Axis[0].y + out->y;
	out->z = proj0 * m_Axis[0].z + out->z;
	out->x = proj1 * m_Axis[1].x + out->x;
	out->y = proj1 * m_Axis[1].y + out->y;
	out->z = proj1 * m_Axis[1].z + out->z;
	out->x = proj2 * m_Axis[2].x + out->x;
	out->y = proj2 * m_Axis[2].y + out->y;
	out->z = proj2 * m_Axis[2].z + out->z;
}

// The sign bit of a float (the original passes the float through a stack slot).
inline unsigned int SignBit(float p_value)
{
	return *(unsigned int*) &p_value & 0x80000000;
}

// FUNCTION: LEGORACERS2 0x505630
int scOBox::Intersect(scSphere& p_sphere, int p_flag)
{
	float radius = p_sphere.m_Radius;
	Vector rel = p_sphere.m_Centre;
	float* half = &m_Half.x;
	float pen[3];
	float dist[3];
	unsigned int mask = 0;
	int i;

	rel.x = rel.x - m_Centre.x;
	rel.y = rel.y - m_Centre.y;
	rel.z = rel.z - m_Centre.z;

	for (i = 0; i < 3; i++) {
		Vector* ax = &m_Axis[i];
		float d = (rel.z * ax->z + rel.x * ax->x) + rel.y * ax->y;
		dist[i] = d;
		float a = AbsBits(d);
		pen[i] = radius + half[i] - a;
		if (pen[i] < 0.0f) {
			return 0;
		}
		mask |= a < half[i] ? 0 : 1 << i;
	}

	cCollisionInfo* c = &pCollisionManager->m_Contacts[pCollisionManager->m_Count];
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
		float sgn;
		const Vector* axes = m_Axis;
		if (rel.z * axes[axis].z + rel.y * axes[axis].y + rel.x * axes[axis].x > 0.0f) {
			sgn = -1.0f;
		}
		else {
			sgn = 1.0f;
		}
		float* depth = &pen[axis];
		c->m_Depth = *depth;
		Vector* n0 = &c->m_Normal;
		*n0 = axes[axis];
		Vector* n1 = &c->m_DepthDir;
		n0->x = sgn * n0->x;
		n0->y = sgn * n0->y;
		n0->z = sgn * n0->z;
		*n1 = *n0;
		c->m_PointA = p_sphere.m_Centre;
		c->m_FeatureFlags &= 0xfffd;
		float r = radius - *depth;
		c->m_PointA.x = r * n0->x + c->m_PointA.x;
		c->m_PointA.y = r * n0->y + c->m_PointA.y;
		c->m_PointA.z = r * n0->z + c->m_PointA.z;
		if (p_flag != 0) {
			float d = c->m_Depth;
			c->m_PointA.x = d * n1->x + c->m_PointA.x;
			c->m_PointA.y = d * n1->y + c->m_PointA.y;
			c->m_PointA.z = d * n1->z + c->m_PointA.z;
			n0->x = n0->x * -1.0f;
			n0->y = n0->y * -1.0f;
			n0->z = n0->z * -1.0f;
			c->m_DepthDir = c->m_Normal;
		}
		pCollisionManager->CountContact(); // PS2: each case counts its own contact (two inline copies, op47)
		return 1;
	}
	case 3:
	case 5:
	case 6:
	case 7: {
		// outside an edge or a corner: push out along the offset from the nearest point
		float vx = 0.0f;
		rel.y = 0.0f;
		rel.z = 0.0f;
		if (mask & 1) {
			float s = SignBit(dist[0]) ? radius - pen[0] : -(radius - pen[0]);
			vx = s * m_Axis[0].x;
			rel.y = s * m_Axis[0].y;
			rel.z = s * m_Axis[0].z;
		}
		if (mask & 2) {
			float s = SignBit(dist[1]) ? radius - pen[1] : -(radius - pen[1]);
			vx = s * m_Axis[1].x + vx;
			rel.y = s * m_Axis[1].y + rel.y;
			rel.z = s * m_Axis[1].z + rel.z;
		}
		if (mask & 4) {
			float s = SignBit(dist[2]) ? radius - pen[2] : -(radius - pen[2]);
			vx = s * m_Axis[2].x + vx;
			rel.y = s * m_Axis[2].y + rel.y;
			rel.z = s * m_Axis[2].z + rel.z;
		}
		float lenSq = (rel.z * rel.z + rel.y * rel.y) + vx * vx;
		if (lenSq > p_sphere.m_RadiusSq) {
			return 0;
		}
		float len = sqrtf(lenSq);
		float inv = 1.0f / len;
		rel.x = vx * inv;
		rel.y *= inv;
		rel.z *= inv;
		Vector* n0 = &c->m_Normal;
		*n0 = rel;
		float depth = radius - len;
		c->m_Depth = depth;
		Vector* n1 = &c->m_DepthDir;
		*n1 = rel;
		c->m_PointA = p_sphere.m_Centre;
		float r = radius;
		r -= depth;
		c->m_PointA.x = r * n1->x + c->m_PointA.x;
		c->m_PointA.y = r * n1->y + c->m_PointA.y;
		c->m_PointA.z = r * n1->z + c->m_PointA.z;
		c->m_FeatureFlags &= 0xfffd;
		if (p_flag != 0) {
			c->m_PointA.x = depth * n1->x + c->m_PointA.x;
			c->m_PointA.y = depth * n1->y + c->m_PointA.y;
			c->m_PointA.z = depth * n1->z + c->m_PointA.z;
			n0->x = n0->x * -1.0f;
			n0->y = n0->y * -1.0f;
			n0->z = n0->z * -1.0f;
			c->m_DepthDir = c->m_Normal;
		}
		pCollisionManager->CountContact();
		return 1;
	}
	default:
		return 0;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x505ae0
int scOBox::Overlap(const scOBox& p_other, Vector& p_rel, Vector* p_axes, float* p_depths) const
{
	p_rel = p_other.m_Centre;
	p_rel -= m_Centre;
	const Vector* A = m_Axis;
	const Vector* B = p_other.m_Axis;

	// rt6: every float chain below is written with the original's grouping (read from its x87 code; it was the
	// race culprit at frame 30: VC6 regrouped the unparenthesised chains). Dots are (z*z' + y*y') + x*x'.
	// absolute dot products of A's axes with B's axes: cNM = |A_n . B_m|
	// c00 stays written out: through FUN_inline_Dot VC6 regroups this first one to y + (z + x) (fporder; the
	// original is (z + y) + x, which the dot gives for c01 / c02).
	float c00 = AbsBits(((A[0].z * B[0].z) + (A[0].y * B[0].y)) + (B[0].x * A[0].x));
	const Vector* b1 = &B[1];
	float c01 = AbsBits(B[1].Dot(A[0]));
	const Vector* b2 = &B[2];
	float c02 = AbsBits(B[2].Dot(A[0]));
	*p_axes = A[0];
	*p_depths = ((((c02 * p_other.m_Half.z) + c01 * p_other.m_Half.y) + (c00 * p_other.m_Half.x)) + m_Half.x) -
			AbsBits(((p_axes->z * p_rel.z) + (p_axes->y * p_rel.y)) + (p_rel.x * p_axes->x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	const Vector* a1 = &A[1];
	float c10 = AbsBits(((a1->z * B[0].z) + (a1->y * B[0].y)) + (B[0].x * a1->x));
	float c11 = AbsBits(((a1->z * b1->z) + (a1->y * b1->y)) + (a1->x * b1->x));
	float c12 = AbsBits(((a1->z * b2->z) + (a1->y * b2->y)) + (b2->x * a1->x));
	*p_axes = *a1;
	*p_depths = ((((c12 * p_other.m_Half.z) + (c11 * p_other.m_Half.y)) + (c10 * p_other.m_Half.x)) + m_Half.y) -
			AbsBits(((p_axes->z * p_rel.z) + (p_axes->y * p_rel.y)) + (p_rel.x * p_axes->x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	const Vector* a2 = &A[2];
	float c20 = AbsBits(((a2->z * B[0].z) + (a2->y * B[0].y)) + (B[0].x * a2->x));
	float c21 = AbsBits(((a2->z * b1->z) + (a2->y * b1->y)) + (a2->x * b1->x));
	float c22 = AbsBits(((a2->z * b2->z) + (a2->y * b2->y)) + (a2->x * b2->x));
	*p_axes = *a2;
	*p_depths = ((((c22 * p_other.m_Half.z) + (c21 * p_other.m_Half.y)) + (c20 * p_other.m_Half.x)) + m_Half.z) -
			AbsBits(((p_axes->z * p_rel.z) + (p_axes->y * p_rel.y)) + (p_rel.x * p_axes->x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	*p_axes = B[0];
	*p_depths = ((((c00 * m_Half.x) + (c20 * m_Half.z)) + (c10 * m_Half.y)) + p_other.m_Half.x) -
			AbsBits(((p_axes->z * p_rel.z) + (p_axes->y * p_rel.y)) + (p_rel.x * p_axes->x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	*p_axes = *b1;
	*p_depths = ((((c01 * m_Half.x) + (c21 * m_Half.z)) + (c11 * m_Half.y)) + p_other.m_Half.y) -
			AbsBits(((p_axes->z * p_rel.z) + (p_axes->y * p_rel.y)) + (p_rel.x * p_axes->x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	*p_axes = *b2;
	*p_depths = ((((c02 * m_Half.x) + (c22 * m_Half.z)) + (c12 * m_Half.y)) + p_other.m_Half.z) -
			AbsBits(((p_axes->z * p_rel.z) + (p_axes->y * p_rel.y)) + (p_rel.x * p_axes->x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	// cross products A_i x B_j

	p_axes->Cross(B[0], A[0]);
	*p_depths = (((c01 * p_other.m_Half.z) + (c02 * p_other.m_Half.y)) + ((c10 * m_Half.z) + (c20 * m_Half.y))) -
			AbsBits(((p_axes->y * p_rel.y) + (p_rel.z * p_axes->z)) + (p_axes->x * p_rel.x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->Cross(B[0], *a1);
	*p_depths = (((c11 * p_other.m_Half.z) + (c12 * p_other.m_Half.y)) + ((c20 * m_Half.x) + (c00 * m_Half.z))) -
			AbsBits(((p_axes->y * p_rel.y) + (p_rel.z * p_axes->z)) + (p_axes->x * p_rel.x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->Cross(B[0], A[2]);
	*p_depths = (((c10 * m_Half.x) + (c00 * m_Half.y)) + ((c21 * p_other.m_Half.z) + (c22 * p_other.m_Half.y))) -
			AbsBits(((p_axes->y * p_rel.y) + (p_rel.z * p_axes->z)) + (p_axes->x * p_rel.x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->Cross(*b1, A[0]);
	*p_depths = (((c00 * p_other.m_Half.z) + (c02 * p_other.m_Half.x)) + ((c11 * m_Half.z) + (c21 * m_Half.y))) -
			AbsBits(((p_axes->y * p_rel.y) + (p_rel.z * p_axes->z)) + (p_axes->x * p_rel.x));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->Cross(B[1], *a1);
	*p_depths = (((c10 * p_other.m_Half.z) + (c12 * p_other.m_Half.x)) + ((c21 * m_Half.x) + (c01 * m_Half.z))) -
			 AbsBits(((p_axes->y * p_rel.y) + (p_axes->x * p_rel.x)) + (p_rel.z * p_axes->z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->Cross(*b1, *a2);
	*p_depths = (((c11 * m_Half.x) + (c01 * m_Half.y)) + ((c20 * p_other.m_Half.z) + (c22 * p_other.m_Half.x))) -
			 AbsBits(((p_axes->y * p_rel.y) + (p_axes->x * p_rel.x)) + (p_rel.z * p_axes->z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->Cross(B[2], A[0]);
	*p_depths = ((c01 * p_other.m_Half.x + c00 * p_other.m_Half.y) + (c12 * m_Half.z + c22 * m_Half.y)) -
			 AbsBits(((p_axes->y * p_rel.y) + (p_axes->x * p_rel.x)) + (p_rel.z * p_axes->z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->Cross(*b2, *a1);
	*p_depths = (((c22 * m_Half.x) + (c02 * m_Half.z)) + ((c10 * p_other.m_Half.y) + (c11 * p_other.m_Half.x))) -
			 AbsBits(((p_axes->y * p_rel.y) + (p_axes->x * p_rel.x)) + (p_rel.z * p_axes->z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	p_axes++;
	p_depths++;

	p_axes->Cross(*b2, A[2]);
	*p_depths = (((c12 * m_Half.x) + (c02 * m_Half.y)) + ((c20 * p_other.m_Half.y) + (c21 * p_other.m_Half.x))) -
			 AbsBits(((p_axes->y * p_rel.y) + (p_axes->x * p_rel.x)) + (p_rel.z * p_axes->z));
	if (*p_depths < 0.0f) {
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x506580
int scOBox::FindMinBoxOverlap(const scOBox& p_other, Vector& p_rel, Vector& p_axis, float& p_depth, int& p_index) const
{
	Vector axes[15];
	float depths[15];
	float scale;
	int i;

	if (Overlap(p_other, p_rel, axes, depths) == 0) {
		return 0;
	}

	scale = 1.0f;
	p_depth = 1e6f;
	for (i = 0; i < 15; i++) {
		float z = axes[i].z;
		float y = axes[i].y;
		float x = axes[i].x;
		float lenSq = ((x * x) + (z * z)) + (y * y); // rt6: the original's grouping (race culprit)
		if (lenSq >= 1e-7f) {
			float len = sqrtf(lenSq);
			depths[i] /= len;
			if (depths[i] < p_depth) {
				p_depth = depths[i];
				p_index = i;
				scale = len;
			}
		}
	}
	scale = RECIP(scale);
	i = p_index;
	p_axis = axes[i];
	p_axis.x = scale * p_axis.x;
	p_axis.y = scale * p_axis.y;
	p_axis.z = scale * p_axis.z;
	if (((p_axis.z * p_rel.z) + (p_axis.y * p_rel.y)) + (p_axis.x * p_rel.x) > 0.0f) {
		p_axis.x = p_axis.x * -1.0f;
		p_axis.y = p_axis.y * -1.0f;
		p_axis.z = p_axis.z * -1.0f;
	}
	return 1;
}


// FUNCTION: LEGORACERS2 0x5066f0
int scOBox::Intersect(scOBox& p_other)
{
	Vector rel;
	Vector axis;
	float depth;
	int index;
	Vector* n;

	if (FindMinBoxOverlap(p_other, rel, axis, depth, index) == 0) {
		return 0;
	}

	cCollisionInfo* c = &pCollisionManager->m_Contacts[pCollisionManager->m_Count];
	switch (index) {
	case 0:
	case 1:
	case 2: {
		// op54 ID-SHIFT (G111 realised as named locals): point / dir / back are 3 user symbols first referenced before
		// `n`, giving n id&7 = 0 - the X16 tie with the cross product's index-address temp then loads oaxes[ia] first
		// as the original (98.08 -> 98.85; same score as 3 dead pads at the top).
		Vector* point = &c->m_PointA;
		const Vector* dir = &axis;
		p_other.FindMax(*dir, point);
		c->m_FeatureFlags &= 0xfffd;
		c->m_Normal = axis;
		c->m_DepthDir = axis;
		c->m_Depth = depth;
		float back = -depth;
		c->m_PointA.AddScaled(c->m_Normal, back); // PS2: AddScaled through the stored normal
		pCollisionManager->CountContact(); // PS2: each case counts its own contact (three inline copies, op47)
		break;
	}
	case 3:
	case 4:
	case 5:
		FindMin(axis, &c->m_PointA);
		c->m_FeatureFlags &= 0xfffd;
		c->m_Normal = axis;
		c->m_DepthDir = axis;
		c->m_Depth = depth;
		pCollisionManager->CountContact();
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
		c->m_FeatureFlags &= 0xfffd;
		n = &c->m_Normal;
		Vector pA;
		Vector pB;

		*n = axis;
		c->m_DepthDir = axis;
		c->m_Depth = depth;
		FindMin(*n, &pA);
		p_other.FindMax(*n, &pB);
		// idx1 (IDX-FOLD): base-pointer locals with each element read spelled `axes[i].f` keep the member offset as a
		// displacement (`lea r,[i+i*2]; [p+r*4+0x10]`); a named element pointer `&m_axis[i]` folds it into the index.
		// Both locals declared together: the cross product's fmul operand order (X16 temp ids) follows.
		Vector* oaxes = p_other.m_Axis;
		Vector* axes = m_Axis;
		float cx = oaxes[ia].y * n->x - oaxes[ia].x * n->y;
		float cy = n->y * oaxes[ia].z - oaxes[ia].y * n->z;
		float cz = oaxes[ia].x * n->z - oaxes[ia].z * n->x;
		float denom = axes[ib].x * cy + axes[ib].y * cz + axes[ib].z * cx;
		if (AbsBits(denom) < 1e-7f) {
			return 0;
		}
		c->m_PointA = pA;
		// op59: PS2 scOBox::Intersect: the dots are written out x, y, z with the point (and the axis) as the first
		// operand, pB.c - pA.c then the divide; no Vector dot inline exists on PS2. cx/cy/cz = (n x o).z/.x/.y.
		float t = ((pB.x * cy + pB.y * cz + pB.z * cx) - (pA.x * cy + pA.y * cz + pA.z * cx)) / denom;
		c->m_PointA.AddScaled(axes[ib], t);
		pCollisionManager->CountContact();
		return 1;
	}
	default:
		return 1;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x5069e0
void scOBox::GetBoundingSphere(scSphere& p_sphere) const
{
	p_sphere.m_Centre = m_Centre;
	p_sphere.m_Radius = sqrtf(m_Half.z * m_Half.z + m_Half.y * m_Half.y + m_Half.x * m_Half.x);
}

// 0x506a30 / 0x506b90 (GetPmin / GetPmax): the extent sums are UNPARENTHESISED on purpose. VC6 regroups them to the original's
// (a0 + a2) + a1 only in this spelling (member access, no `float* f` view; explicit parentheses put the three
// Abs expansions in the wrong order). The grouping is behaviour: after ANY change to these two functions or to
// AbsBits run tools/fporder.py 0x506a30 0x506b90 (must report 0 only-in-orig / 0 only-in-ours).
// FUNCTION: LEGORACERS2 0x506a30
Vector scOBox::GetPmin() const
{
	Vector extent;
	extent.x = AbsBits(m_Axis[0].x) * m_Half.x + AbsBits(m_Axis[1].x) * m_Half.y + AbsBits(m_Axis[2].x) * m_Half.z;
	extent.y = AbsBits(m_Axis[0].y) * m_Half.x + AbsBits(m_Axis[1].y) * m_Half.y + AbsBits(m_Axis[2].y) * m_Half.z;
	extent.z = AbsBits(m_Axis[0].z) * m_Half.x + AbsBits(m_Axis[1].z) * m_Half.y + AbsBits(m_Axis[2].z) * m_Half.z;
	Vector corner = m_Centre;
	corner -= extent;
	return corner;
}

// FUNCTION: LEGORACERS2 0x506b90
Vector scOBox::GetPmax() const
{
	Vector extent;
	extent.x = AbsBits(m_Axis[0].x) * m_Half.x + AbsBits(m_Axis[1].x) * m_Half.y + AbsBits(m_Axis[2].x) * m_Half.z;
	extent.y = AbsBits(m_Axis[0].y) * m_Half.x + AbsBits(m_Axis[1].y) * m_Half.y + AbsBits(m_Axis[2].y) * m_Half.z;
	extent.z = AbsBits(m_Axis[0].z) * m_Half.x + AbsBits(m_Axis[1].z) * m_Half.y + AbsBits(m_Axis[2].z) * m_Half.z;
	Vector corner = m_Centre;
	corner += extent;
	return corner;
}

// FUNCTION: LEGORACERS2 0x506cf0
float scOBox::FindCollisionDepth(const Vector& p_origin, const Vector& p_dir) const
{
	const Vector* origin = &p_origin;
	const Vector* dir = &p_dir;
	const float* half = &m_Half.x;
	const Vector* axis = m_Axis;
	float best = 1e7f;
	int found = 0;
	int i;

	// rt6: every chain is written with the original's grouping
	for (i = 3; i != 0; i--) {
		Vector n = *axis;
		float nx = n.x * dir->x;
		float ny = n.y * dir->y;
		if (((n.z * dir->z) + nx) + ny > 0.0f) {
			n *= -1.0f;
		}
		Vector rel = *origin;
		rel -= m_Centre;
		float dn = ((n.z * dir->z) + (n.x * dir->x)) + (n.y * dir->y);
		if (dn <= -1e-6f) {
			float hit = (-*half - rel.Dot(n)) / dn;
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
void scOBox::BuildBoundingBox(cCollisionObject** p_list, int p_count, const Vector* p_min, const Vector* p_max)
{
	const Vector* pmin = p_min;
	const Vector* pmax = p_max;
	Vector lo;
	Vector hi;
	lo.x = 1e6f;
	lo.y = 1e6f;
	lo.z = 1e6f;
	hi.x = -1e6f;
	hi.y = -1e6f;
	hi.z = -1e6f;

	if (0 < p_count) {
		cCollisionObject** list = p_list;
		int count = p_count;
		do {
			if (*list != 0 && (*list)->m_pModel != 0) {
				scOBox box;
				(*list)->GetOBox(box);
				Vector bmax = box.GetPmax();
				Vector bmin = box.GetPmin();
				FUN_00507120(&lo, bmin);
				FUN_00507170(&hi, bmax);
			}
			list++;
			count--;
		} while (count != 0);
		if (lo.x <= hi.x && lo.y <= hi.y && lo.z <= hi.z) {
			goto haveBounds;
		}
	}
	{
		Vector dflt;
		dflt.Set(-0.1f, -0.1f, -0.1f);
		lo = dflt;
	}
	{
		Vector dflt;
		dflt.Set(0.1f, 0.1f, 0.1f);
		hi = dflt;
	}
haveBounds:
	if (pmin != 0) {
		if (lo.x < pmin->x) {
			lo.x = pmin->x;
		}
		if (lo.y < pmin->y) {
			lo.y = pmin->y;
		}
		if (lo.z < pmin->z) {
			lo.z = pmin->z;
		}
	}
	if (pmax != 0) {
		// the original compares hi first (fld hi / fcomp max / test 0x41): a NaN keeps hi
		if (hi.x > pmax->x) {
			hi.x = pmax->x;
		}
		if (hi.y > pmax->y) {
			hi.y = pmax->y;
		}
		if (hi.z > pmax->z) {
			hi.z = pmax->z;
		}
	}
	m_Centre = hi;
	m_Half = hi;
	m_Centre.x = (lo.x + m_Centre.x) * 0.5f;
	m_Centre.y = (lo.y + m_Centre.y) * 0.5f;
	m_Centre.z = (lo.z + m_Centre.z) * 0.5f;
	m_Half -= lo;
	m_Half *= 0.5f;

	unsigned int col = 0;
	unsigned int row = 0;
	unsigned int base = 0;
	do {
		col = 0;
		do {
			if (row == col) {
				(&m_Axis[0].x)[base + col] = 1.0f; // base = row * 3 over the three axes
			}
			else {
				(&m_Axis[0].x)[base + col] = 0.0f;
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
	if (p_v.x < p_dst->x) {
		p_dst->x = p_v.x;
	}
	if (p_v.y < p_dst->y) {
		p_dst->y = p_v.y;
	}
	if (p_v.z < p_dst->z) {
		p_dst->z = p_v.z;
	}
}

// FUNCTION: LEGORACERS2 0x507170
void FUN_00507170(Vector* p_dst, Vector p_v)
{
	if (p_v.x > p_dst->x) {
		p_dst->x = p_v.x;
	}
	if (p_v.y > p_dst->y) {
		p_dst->y = p_v.y;
	}
	if (p_v.z > p_dst->z) {
		p_dst->z = p_v.z;
	}
}

// FUNCTION: LEGORACERS2 0x5071c0
int scEdge::ComputeDepthAndNormal(scOBox* p_box, cCollisionInfo* p_out)
{
	if (p_box == 0) {
		return 0;
	}

	if (m_pD != 0 && m_pC != 0) {
		p_out->m_Normal = m_pC->m_Normal;
		p_out->m_Normal += m_pD->m_Normal;
	}
	else {
		p_out->m_Normal = m_pA->m_Normal;
		p_out->m_Normal += m_pB->m_Normal;
	}
	float len = sqrtf(p_out->m_Normal.GetLengthSquared());
	if (len < 1e-4f) {
		return 0;
	}
	p_out->m_Normal *= 1.0f / len;
	p_out->m_Normal *= -1.0f;
	p_out->m_DepthDir = p_out->m_Normal;
	p_out->m_Depth = p_box->FindCollisionDepth(p_out->m_PointA, p_out->m_Normal);
	return 1;
}
