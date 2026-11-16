#include "collisionbody.h"
#include "collisiongrid.h"
#include "hullhits.h"
#include "hullmodel.h"

#include "maths.h"

#include <math.h>

// Compilation unit 0x5052f0 - 0x507300: the oriented box (cUnk0x505300: centre, three axes, three
// half extents; 15 floats) and its tests. Starts with the maths.h initialiser pair (0x5052e0 /
// 0x5052f0). Contacts are appended to the contact buffer *g_unk0x679e30 (at most 256).
//
// The geometry is written over the raw float layout as in the original:
//   f[0..2] centre, f[3..5] axis 0, f[6..8] axis 1, f[9..11] axis 2, f[12..14] half extents.

// Absolute value through the sign bit (the original passes the float through a stack slot).
inline float FUN_inline_Abs(float p_value)
{
	*(int*) &p_value &= 0x7fffffff;
	return p_value;
}

void FUN_00507120(sVec3* p_dst, sVec3 p_v);
void FUN_00507170(sVec3* p_dst, sVec3 p_v);

// FUNCTION: LEGORACERS2 0x505300
cUnk0x505300::cUnk0x505300()
{
	sVec3 zeroA;
	zeroA.FUN_inline_Set(0, 0, 0);
	m_centre = zeroA;
	sVec3 zeroB;
	zeroB.FUN_inline_Set(0, 0, 0);
	m_half = zeroB;
}

// FUNCTION: LEGORACERS2 0x505370
void cUnk0x505300::FUN_00505370(float* p_dir, float* p_out)
{
	float* f = (float*) this;
	float a = *p_dir * f[3] + (f[5] * p_dir[2] + f[4] * p_dir[1]);
	float b = *p_dir * f[6] + (f[8] * p_dir[2] + f[7] * p_dir[1]);
	float c = *p_dir * f[9] + (f[11] * p_dir[2] + f[10] * p_dir[1]);

	if (a < -0.05f) {
		a = f[12];
	}
	else if (a > 0.05f) {
		a = -f[12];
	}
	else {
		a = 0.0f;
	}
	if (b < -0.05f) {
		b = f[13];
	}
	else if (b > 0.05f) {
		b = -f[13];
	}
	else {
		b = 0.0f;
	}
	if (c < -0.05f) {
		c = f[14];
	}
	else if (c > 0.05f) {
		c = -f[14];
	}
	else {
		c = 0.0f;
	}

	p_out[0] = f[0];
	p_out[1] = f[1];
	p_out[2] = f[2];
	p_out[0] = a * f[3] + p_out[0];
	p_out[1] = a * f[4] + p_out[1];
	p_out[2] = a * f[5] + p_out[2];
	p_out[0] = b * f[6] + p_out[0];
	p_out[1] = b * f[7] + p_out[1];
	p_out[2] = b * f[8] + p_out[2];
	p_out[0] = c * f[9] + p_out[0];
	p_out[1] = c * f[10] + p_out[1];
	p_out[2] = c * f[11] + p_out[2];
}

// FUNCTION: LEGORACERS2 0x5054d0
void cUnk0x505300::FUN_005054d0(float* p_dir, float* p_out)
{
	float* f = (float*) this;
	float a = *p_dir * f[3] + (f[5] * p_dir[2] + f[4] * p_dir[1]);
	float b = *p_dir * f[6] + (f[8] * p_dir[2] + f[7] * p_dir[1]);
	float c = *p_dir * f[9] + (f[11] * p_dir[2] + f[10] * p_dir[1]);

	if (a < -0.05f) {
		a = -f[12];
	}
	else if (a > 0.05f) {
		a = f[12];
	}
	else {
		a = 0.0f;
	}
	if (b < -0.05f) {
		b = -f[13];
	}
	else if (b > 0.05f) {
		b = f[13];
	}
	else {
		b = 0.0f;
	}
	if (c < -0.05f) {
		c = -f[14];
	}
	else if (c > 0.05f) {
		c = f[14];
	}
	else {
		c = 0.0f;
	}

	p_out[0] = f[0];
	p_out[1] = f[1];
	p_out[2] = f[2];
	p_out[0] = a * f[3] + p_out[0];
	p_out[1] = a * f[4] + p_out[1];
	p_out[2] = a * f[5] + p_out[2];
	p_out[0] = b * f[6] + p_out[0];
	p_out[1] = b * f[7] + p_out[1];
	p_out[2] = b * f[8] + p_out[2];
	p_out[0] = c * f[9] + p_out[0];
	p_out[1] = c * f[10] + p_out[1];
	p_out[2] = c * f[11] + p_out[2];
}

// The sign bit of a float (the original passes the float through a stack slot).
inline unsigned int FUN_inline_SignBit(float p_value)
{
	return *(unsigned int*) &p_value & 0x80000000;
}

// FUNCTION: LEGORACERS2 0x505630
int cUnk0x505300::FUN_00505630(float* p_sphere, int p_flag)
{
	float* f = (float*) this;
	float radius = p_sphere[3];
	sVec3 rel = *(sVec3*) p_sphere;
	float pen[3];
	float dist[3];
	unsigned int mask = 0;
	int i;

	rel.m_x = rel.m_x - f[0];
	rel.m_y = rel.m_y - f[1];
	rel.m_z = rel.m_z - f[2];

	for (i = 0; i < 3; i++) {
		float d = (rel.m_x * f[3 + i * 3] + rel.m_z * f[5 + i * 3]) + rel.m_y * f[4 + i * 3];
		dist[i] = d;
		float a = FUN_inline_Abs(d);
		pen[i] = (radius + f[12 + i]) - a;
		if (pen[i] < 0.0f) {
			return 0;
		}
		mask |= a < f[12 + i] ? 0 : 1 << i;
	}

	sContact* c = &g_unk0x679e30->m_contacts[g_unk0x679e30->m_count];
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
		float* n = f + axis * 3 + 3;
		float sgn;
		if (rel.m_z * n[2] + rel.m_y * n[1] + rel.m_x * n[0] > 0.0f) {
			sgn = -1.0f;
		}
		else {
			sgn = 1.0f;
		}
		float* depth = &pen[axis];
		c->m_unk0x24 = *depth;
		sVec3* n0 = &c->m_unk0x0c;
		*n0 = *(sVec3*) n;
		sVec3* n1 = &c->m_unk0x18;
		n0->m_x = sgn * n0->m_x;
		n0->m_y = sgn * n0->m_y;
		n0->m_z = sgn * n0->m_z;
		*n1 = *n0;
		c->m_unk0x00 = *(sVec3*) p_sphere;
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
			*n1 = *n0;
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
			float s = radius - pen[0];
			if (!FUN_inline_SignBit(dist[0])) {
				s = -s;
			}
			vx = s * f[3];
			rel.m_y = s * f[4];
			rel.m_z = s * f[5];
		}
		if (mask & 2) {
			float s = radius - pen[1];
			if (!FUN_inline_SignBit(dist[1])) {
				s = -s;
			}
			vx = s * f[6] + vx;
			rel.m_y = s * f[7] + rel.m_y;
			rel.m_z = s * f[8] + rel.m_z;
		}
		if (mask & 4) {
			float s = radius - pen[2];
			if (!FUN_inline_SignBit(dist[2])) {
				s = -s;
			}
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
		rel.m_y = rel.m_y * inv;
		rel.m_z = rel.m_z * inv;
		sVec3* n0 = &c->m_unk0x0c;
		*n0 = rel;
		float depth = radius - len;
		c->m_unk0x24 = depth;
		sVec3* n1 = &c->m_unk0x18;
		*n1 = rel;
		c->m_unk0x00 = *(sVec3*) p_sphere;
		float r = radius - depth;
		c->m_unk0x00.m_x = r * n1->m_x + c->m_unk0x00.m_x;
		c->m_unk0x00.m_y = r * n1->m_y + c->m_unk0x00.m_y;
		c->m_unk0x4a &= 0xfffd;
		c->m_unk0x00.m_z = r * n1->m_z + c->m_unk0x00.m_z;
		if (p_flag != 0) {
			c->m_unk0x00.m_x = depth * n1->m_x + c->m_unk0x00.m_x;
			c->m_unk0x00.m_y = depth * n1->m_y + c->m_unk0x00.m_y;
			c->m_unk0x00.m_z = depth * n1->m_z + c->m_unk0x00.m_z;
			n0->m_x = n0->m_x * -1.0f;
			n0->m_y = n0->m_y * -1.0f;
			n0->m_z = n0->m_z * -1.0f;
			*n1 = *n0;
		}
		break;
	}
	default:
		return 0;
	}

	if (g_unk0x679e30->m_count < 0xff) {
		g_unk0x679e30->m_count++;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x505ae0
int cUnk0x505300::FUN_00505ae0(cUnk0x505300* p_other, float* p_rel, float* p_axes, float* p_depths)
{
	float* a = (float*) this;
	float* b = (float*) p_other;
	float* rel = p_rel;
	float* ax = p_axes;
	float* dp = p_depths;

	rel[0] = b[0];
	rel[1] = b[1];
	rel[2] = b[2];
	rel[0] = rel[0] - a[0];
	rel[1] = rel[1] - a[1];
	rel[2] = rel[2] - a[2];

	// rt6: every float chain below is written with the original's grouping (read from its x87 code; it was the
	// race culprit at frame 30: VC6 regrouped the unparenthesised chains). Dots are (z*z' + y*y') + x*x'.
	// absolute dot products of A's axes with B's axes: cNM = |A_n . B_m|
	float c00 = FUN_inline_Abs(((a[5] * b[5]) + (a[4] * b[4])) + (b[3] * a[3]));
	float c01 = FUN_inline_Abs(((b[8] * a[5]) + (b[7] * a[4])) + (b[6] * a[3]));
	float c02 = FUN_inline_Abs(((b[11] * a[5]) + (b[10] * a[4])) + (a[3] * b[9]));
	ax[0] = a[3];
	ax[1] = a[4];
	ax[2] = a[5];
	dp[0] = ((((c02 * b[14]) + (c01 * b[13])) + (c00 * b[12])) + a[12]) -
			FUN_inline_Abs(((ax[2] * rel[2]) + (ax[1] * rel[1])) + (rel[0] * ax[0]));
	if (dp[0] < 0.0f) {
		return 0;
	}

	float c10 = FUN_inline_Abs(((a[8] * b[5]) + (a[7] * b[4])) + (b[3] * a[6]));
	float c11 = FUN_inline_Abs(((a[8] * b[8]) + (a[7] * b[7])) + (a[6] * b[6]));
	float c12 = FUN_inline_Abs(((a[8] * b[11]) + (a[7] * b[10])) + (b[9] * a[6]));
	ax[3] = a[6];
	ax[4] = a[7];
	ax[5] = a[8];
	dp[1] = ((((c12 * b[14]) + (c11 * b[13])) + (c10 * b[12])) + a[13]) -
			FUN_inline_Abs(((ax[5] * rel[2]) + (ax[4] * rel[1])) + (rel[0] * ax[3]));
	if (dp[1] < 0.0f) {
		return 0;
	}

	float c20 = FUN_inline_Abs(((a[11] * b[5]) + (a[10] * b[4])) + (b[3] * a[9]));
	float c21 = FUN_inline_Abs(((a[11] * b[8]) + (a[10] * b[7])) + (a[9] * b[6]));
	float c22 = FUN_inline_Abs(((a[11] * b[11]) + (a[10] * b[10])) + (a[9] * b[9]));
	ax[6] = a[9];
	ax[7] = a[10];
	ax[8] = a[11];
	dp[2] = ((((c22 * b[14]) + (c21 * b[13])) + (c20 * b[12])) + a[14]) -
			FUN_inline_Abs(((ax[8] * rel[2]) + (ax[7] * rel[1])) + (rel[0] * ax[6]));
	if (dp[2] < 0.0f) {
		return 0;
	}

	ax[9] = b[3];
	ax[10] = b[4];
	ax[11] = b[5];
	dp[3] = ((((c00 * a[12]) + (c20 * a[14])) + (c10 * a[13])) + b[12]) -
			FUN_inline_Abs(((ax[11] * rel[2]) + (ax[10] * rel[1])) + (rel[0] * ax[9]));
	if (dp[3] < 0.0f) {
		return 0;
	}

	ax[12] = b[6];
	ax[13] = b[7];
	ax[14] = b[8];
	dp[4] = ((((c01 * a[12]) + (c21 * a[14])) + (c11 * a[13])) + b[13]) -
			FUN_inline_Abs(((ax[14] * rel[2]) + (ax[13] * rel[1])) + (rel[0] * ax[12]));
	if (dp[4] < 0.0f) {
		return 0;
	}

	ax[15] = b[9];
	ax[16] = b[10];
	ax[17] = b[11];
	dp[5] = ((((c02 * a[12]) + (c22 * a[14])) + (c12 * a[13])) + b[14]) -
			FUN_inline_Abs(((ax[17] * rel[2]) + (ax[16] * rel[1])) + (rel[0] * ax[15]));
	if (dp[5] < 0.0f) {
		return 0;
	}

	// cross products A_i x B_j
	float x, y;

	x = a[5] * b[4] - a[4] * b[5];
	y = a[3] * b[5] - b[3] * a[5];
	ax[20] = b[3] * a[4] - a[3] * b[4];
	ax[18] = x;
	ax[19] = y;
	dp[6] = (((c01 * b[14]) + (c02 * b[13])) + ((c10 * a[14]) + (c20 * a[13]))) -
			FUN_inline_Abs(((y * rel[1]) + (rel[2] * ax[20])) + (x * rel[0]));
	if (dp[6] < 0.0f) {
		return 0;
	}

	x = a[8] * b[4] - b[5] * a[7];
	y = b[5] * a[6] - b[3] * a[8];
	ax[23] = b[3] * a[7] - b[4] * a[6];
	ax[21] = x;
	ax[22] = y;
	dp[7] = (((c11 * b[14]) + (c12 * b[13])) + ((c20 * a[12]) + (c00 * a[14]))) -
			FUN_inline_Abs(((y * rel[1]) + (rel[2] * ax[23])) + (x * rel[0]));
	if (dp[7] < 0.0f) {
		return 0;
	}

	x = b[4] * a[11] - a[10] * b[5];
	y = b[5] * a[9] - b[3] * a[11];
	ax[26] = b[3] * a[10] - b[4] * a[9];
	ax[24] = x;
	ax[25] = y;
	dp[8] = (((c10 * a[12]) + (c00 * a[13])) + ((c21 * b[14]) + (c22 * b[13]))) -
			FUN_inline_Abs(((y * rel[1]) + (rel[2] * ax[26])) + (x * rel[0]));
	if (dp[8] < 0.0f) {
		return 0;
	}

	x = b[7] * a[5] - a[4] * b[8];
	y = a[3] * b[8] - a[5] * b[6];
	ax[29] = a[4] * b[6] - b[7] * a[3];
	ax[27] = x;
	ax[28] = y;
	dp[9] = (((c00 * b[14]) + (c02 * b[12])) + ((c11 * a[14]) + (c21 * a[13]))) -
			FUN_inline_Abs(((y * rel[1]) + (rel[2] * ax[29])) + (x * rel[0]));
	if (dp[9] < 0.0f) {
		return 0;
	}

	x = a[8] * b[7] - a[7] * b[8];
	y = a[6] * b[8] - b[6] * a[8];
	ax[32] = b[6] * a[7] - a[6] * b[7];
	ax[30] = x;
	ax[31] = y;
	dp[10] = (((c10 * b[14]) + (c12 * b[12])) + ((c21 * a[12]) + (c01 * a[14]))) -
			 FUN_inline_Abs(((y * rel[1]) + (x * rel[0])) + (rel[2] * ax[32]));
	if (dp[10] < 0.0f) {
		return 0;
	}

	x = b[7] * a[11] - b[8] * a[10];
	y = b[8] * a[9] - b[6] * a[11];
	ax[35] = b[6] * a[10] - b[7] * a[9];
	ax[33] = x;
	ax[34] = y;
	dp[11] = (((c11 * a[12]) + (c01 * a[13])) + ((c20 * b[14]) + (c22 * b[12]))) -
			 FUN_inline_Abs(((y * rel[1]) + (x * rel[0])) + (rel[2] * ax[35]));
	if (dp[11] < 0.0f) {
		return 0;
	}

	x = a[5] * b[10] - a[4] * b[11];
	y = a[3] * b[11] - b[9] * a[5];
	ax[38] = b[9] * a[4] - a[3] * b[10];
	ax[36] = x;
	ax[37] = y;
	dp[12] = (((c01 * b[12]) + (c00 * b[13])) + ((c12 * a[14]) + (c22 * a[13]))) -
			 FUN_inline_Abs(((y * rel[1]) + (x * rel[0])) + (rel[2] * ax[38]));
	if (dp[12] < 0.0f) {
		return 0;
	}

	x = b[10] * a[8] - b[11] * a[7];
	y = b[11] * a[6] - b[9] * a[8];
	ax[41] = b[9] * a[7] - b[10] * a[6];
	ax[39] = x;
	ax[40] = y;
	dp[13] = (((c22 * a[12]) + (c02 * a[14])) + ((c10 * b[13]) + (c11 * b[12]))) -
			 FUN_inline_Abs(((y * rel[1]) + (x * rel[0])) + (rel[2] * ax[41]));
	if (dp[13] < 0.0f) {
		return 0;
	}

	x = a[11] * b[10] - a[10] * b[11];
	y = a[9] * b[11] - b[9] * a[11];
	ax[44] = b[9] * a[10] - a[9] * b[10];
	ax[42] = x;
	ax[43] = y;
	dp[14] = (((c12 * a[12]) + (c02 * a[13])) + ((c20 * b[13]) + (c21 * b[12]))) -
			 FUN_inline_Abs(((y * rel[1]) + (x * rel[0])) + (rel[2] * ax[44]));
	if (dp[14] < 0.0f) {
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x506580
int cUnk0x505300::FUN_00506580(cUnk0x505300* p_other, float* p_rel, float* p_axis, float* p_depth, int* p_index)
{
	float axes[45];
	float depths[15];
	float scale = 1.0f;
	int i;
	float* d;
	float* v;

	if (FUN_00505ae0(p_other, p_rel, axes, depths) == 0) {
		return 0;
	}

	*p_depth = 1e6f;
	d = depths;
	v = axes;
	for (i = 0; i < 15; i++, v += 3, d++) {
		float lenSq = ((v[0] * v[0]) + (v[2] * v[2])) + (v[1] * v[1]); // rt6: the original's grouping (race culprit)
		if (1e-7f <= lenSq) {
			float len = sqrtf(lenSq);
			*d = *d / len;
			if (*d < *p_depth) {
				*p_depth = *d;
				*p_index = i;
				scale = len;
			}
		}
	}
	scale = 1.0f / scale;
	i = *p_index;
	p_axis[0] = axes[i * 3];
	p_axis[1] = axes[i * 3 + 1];
	p_axis[2] = axes[i * 3 + 2];
	p_axis[0] = scale * p_axis[0];
	p_axis[1] = scale * p_axis[1];
	p_axis[2] = scale * p_axis[2];
	if (((p_axis[2] * p_rel[2]) + (p_axis[1] * p_rel[1])) + (p_axis[0] * p_rel[0]) <= 0.0f) {
		return 1;
	}
	p_axis[0] = p_axis[0] * -1.0f;
	p_axis[1] = p_axis[1] * -1.0f;
	p_axis[2] = p_axis[2] * -1.0f;
	return 1;
}

// FUNCTION: LEGORACERS2 0x5066f0
int cUnk0x505300::FUN_005066f0(cUnk0x505300* p_other)
{
	float rel[3];
	float axis[3];
	float depth;
	int index;

	if (FUN_00506580(p_other, rel, axis, &depth, &index) == 0) {
		return 0;
	}

	float* c = (float*) &g_unk0x679e30->m_contacts[g_unk0x679e30->m_count];
	switch (index) {
	case 0:
	case 1:
	case 2:
		p_other->FUN_005054d0(axis, c);
		((sContact*) c)->m_unk0x4a &= 0xfffd;
		c[3] = axis[0];
		c[4] = axis[1];
		c[5] = axis[2];
		c[6] = axis[0];
		c[7] = axis[1];
		c[8] = axis[2];
		c[9] = depth;
		depth = -depth;
		c[0] = depth * c[3] + c[0];
		c[1] = depth * c[4] + c[1];
		c[2] = depth * c[5] + c[2];
		break;
	case 3:
	case 4:
	case 5:
		FUN_00505370(axis, c);
		((sContact*) c)->m_unk0x4a &= 0xfffd;
		c[3] = axis[0];
		c[4] = axis[1];
		c[5] = axis[2];
		c[6] = axis[0];
		c[7] = axis[1];
		c[8] = axis[2];
		c[9] = depth;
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
		int ia = (index - 6) / 3;
		int ib = (index - 6) % 3;
		float pA[3];
		float pB[3];
		float* n = c + 3;

		((sContact*) c)->m_unk0x4a &= 0xfffd;
		n[0] = axis[0];
		c[4] = axis[1];
		c[5] = axis[2];
		c[6] = axis[0];
		c[7] = axis[1];
		c[8] = axis[2];
		c[9] = depth;
		FUN_00505370(n, pA);
		p_other->FUN_005054d0(n, pB);
		float* ea = (float*) p_other + 3 + ia * 3;
		float cx = ea[1] * n[0] - ea[0] * c[4];
		float cy = c[4] * ea[2] - ea[1] * c[5];
		float cz = ea[0] * c[5] - ea[2] * n[0];
		float* eb = (float*) this + 3 + ib * 3;
		float denom = cy * eb[0] + (cx * eb[2] + cz * eb[1]);
		if (FUN_inline_Abs(denom) < 1e-7f) {
			return 0;
		}
		c[0] = pA[0];
		c[1] = pA[1];
		c[2] = pA[2];
		// rt6: the original's grouping (z + y) + x on both sides
		float t = ((((pB[2] * cx) + (pB[1] * cz)) + (pB[0] * cy)) - (((pA[2] * cx) + (pA[1] * cz)) + (pA[0] * cy))) / denom;
		c[0] = t * eb[0] + c[0];
		c[1] = t * eb[1] + c[1];
		c[2] = t * eb[2] + c[2];
		if (g_unk0x679e30->m_count < 0xff) {
			g_unk0x679e30->m_count++;
		}
		return 1;
	}
	default:
		return 1;
	}
	if (g_unk0x679e30->m_count < 0xff) {
		g_unk0x679e30->m_count++;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x5069e0
void sUnk0x5069e0Obj::FUN_005069e0(sUnk0x4faea0Arg* p_out)
{
	float* f = (float*) this;
	float* o = (float*) p_out;
	*(sVec3*) o = *(sVec3*) f;
	o[3] = sqrtf(f[14] * f[14] + f[13] * f[13] + f[12] * f[12]);
}

// The extents use an absolute value through an unsigned copy of the bits (the original copies
// each axis component to a stack slot, masks a register copy and reloads it).
static inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x506a30
void cUnk0x505300::FUN_00506a30(float* p_out)
{
	float* f = (float*) this;
	sVec3 e;
	e.m_x = (FUN_inline_AbsBits(f[9]) * f[14] + FUN_inline_AbsBits(f[3]) * f[12]) + FUN_inline_AbsBits(f[6]) * f[13];
	e.m_y = (FUN_inline_AbsBits(f[10]) * f[14] + FUN_inline_AbsBits(f[4]) * f[12]) + FUN_inline_AbsBits(f[7]) * f[13];
	e.m_z = (FUN_inline_AbsBits(f[11]) * f[14] + FUN_inline_AbsBits(f[5]) * f[12]) + FUN_inline_AbsBits(f[8]) * f[13];
	sVec3 r = *(sVec3*) f;
	r -= e;
	*(sVec3*) p_out = r;
}

// FUNCTION: LEGORACERS2 0x506b90
void cUnk0x505300::FUN_00506b90(float* p_out)
{
	float* f = (float*) this;
	sVec3 e;
	e.m_x = (FUN_inline_AbsBits(f[9]) * f[14] + FUN_inline_AbsBits(f[3]) * f[12]) + FUN_inline_AbsBits(f[6]) * f[13];
	e.m_y = (FUN_inline_AbsBits(f[10]) * f[14] + FUN_inline_AbsBits(f[4]) * f[12]) + FUN_inline_AbsBits(f[7]) * f[13];
	e.m_z = (FUN_inline_AbsBits(f[11]) * f[14] + FUN_inline_AbsBits(f[5]) * f[12]) + FUN_inline_AbsBits(f[8]) * f[13];
	sVec3 r = *(sVec3*) f;
	r += e;
	*(sVec3*) p_out = r;
}

// FUNCTION: LEGORACERS2 0x506cf0
float cUnk0x505300::FUN_00506cf0(float* p_origin, float* p_dir)
{
	float* f = (float*) this;
	float best = 1e7f;
	bool found = false;
	float* h = f + 12;
	float* ax = f;
	int i;

	for (i = 3; i != 0; i--) {
		float nx = ax[3];
		float ny = ax[4];
		float nz = ax[5];
		if (0.0f < ny * p_dir[1] + (nx * p_dir[0] + nz * p_dir[2])) {
			nx = nx * -1.0f;
			ny = ny * -1.0f;
			nz = nz * -1.0f;
		}
		float dn = ny * p_dir[1] + (nx * p_dir[0] + nz * p_dir[2]);
		if (dn <= -1e-6f) {
			// rt6: the original's grouping (z + y) + x
			dn = (-*h - ((((p_origin[2] - f[2]) * nz) + ((p_origin[1] - f[1]) * ny)) + ((p_origin[0] - f[0]) * nx))) / dn;
			if (dn < best) {
				found = true;
				best = dn;
			}
		}
		h++;
		ax += 3;
	}
	if (found) {
		if (0.0f <= best) {
			return best;
		}
		return 0.0f;
	}
	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x506e60
void cUnk0x505300::FUN_00506e60(int p_a, int p_b, int p_c, int p_d)
{
	cUnk0x4d7eb0** list = (cUnk0x4d7eb0**) p_a;
	int count = p_b;
	float* pmin = (float*) p_c;
	float* pmax = (float*) p_d;
	float* f = (float*) this;
	sVec3 lo;
	sVec3 hi;
	lo.m_x = 1e6f;
	lo.m_y = 1e6f;
	lo.m_z = 1e6f;
	hi.m_x = -1e6f;
	hi.m_y = -1e6f;
	hi.m_z = -1e6f;

	if (0 < count) {
		do {
			if (*list != 0 && (*list)->m_model != 0) {
				cUnk0x505300 box;
				sVec3 bmin;
				sVec3 bmax;
				(*list)->FUN_004d8330(&box);
				box.FUN_00506b90((float*) &bmax);
				box.FUN_00506a30((float*) &bmin);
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
	lo.m_x = -0.1f;
	lo.m_y = -0.1f;
	lo.m_z = -0.1f;
	hi.m_x = 0.1f;
	hi.m_y = 0.1f;
	hi.m_z = 0.1f;
haveBounds:
	if (pmin != 0) {
		if (lo.m_x < pmin[0]) {
			lo.m_x = pmin[0];
		}
		if (lo.m_y < pmin[1]) {
			lo.m_y = pmin[1];
		}
		if (lo.m_z < pmin[2]) {
			lo.m_z = pmin[2];
		}
	}
	if (pmax != 0) {
		if (pmax[0] < hi.m_x) {
			hi.m_x = pmax[0];
		}
		if (pmax[1] < hi.m_y) {
			hi.m_y = pmax[1];
		}
		if (pmax[2] < hi.m_z) {
			hi.m_z = pmax[2];
		}
	}
	f[0] = hi.m_x;
	f[1] = hi.m_y;
	f[2] = hi.m_z;
	float* h = f + 12;
	float cx = (lo.m_x + f[0]) * 0.5f;
	*h = hi.m_x;
	f[13] = hi.m_y;
	unsigned int row = 0;
	f[0] = cx;
	f[14] = hi.m_z;
	unsigned int base = 0;
	f[1] = (lo.m_y + f[1]) * 0.5f;
	f[2] = (lo.m_z + f[2]) * 0.5f;
	*h = *h - lo.m_x;
	f[13] = f[13] - lo.m_y;
	f[14] = f[14] - lo.m_z;
	*h = *h * 0.5f;
	f[13] = f[13] * 0.5f;
	f[14] = f[14] * 0.5f;
	do {
		unsigned int col = 0;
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
void FUN_00507120(sVec3* p_dst, sVec3 p_v)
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
void FUN_00507170(sVec3* p_dst, sVec3 p_v)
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
int sUnk0x5071c0::FUN_005071c0(cUnk0x505300* p_box, sContact* p_out)
{
	if (p_box == 0) {
		return 0;
	}

	sVec3* n = &p_out->m_unk0x0c;
	if (m_d == 0 || m_c == 0) {
		*n = m_a->m_unk0x0c;
		*n += m_b->m_unk0x0c;
	}
	else {
		*n = m_c->m_normal;
		n->m_x = m_d->m_normal.m_x + n->m_x;
		n->m_y = m_d->m_normal.m_y + n->m_y;
		n->m_z = m_d->m_normal.m_z + n->m_z;
	}
	float len = FUN_inline_Len3(n->m_x, n->m_y, n->m_z);
	if (len < 1e-4f) {
		return 0;
	}
	*n *= 1.0f / len;
	*n *= -1.0f;
	p_out->m_unk0x18 = *n;
	p_out->m_unk0x24 = p_box->FUN_00506cf0((float*) p_out, (float*) n);
	return 1;
}
