#include "maths.h"
#include "gridtrace.h"

#include "collisiongrid.h"
#include "flare.h"

#include <math.h>

// Compilation unit 0x4f8450 - 0x4f8e00. 0x4f8450 (jmp thunk) / 0x4f8460: compiler-generated
// dynamic initialiser of this unit's copy of DOUBLE_PI, from maths.h. Not annotated.

// The cell walkers' dead zone for a direction component (loaded and negated, not folded).
// GLOBAL: LEGORACERS2 0x53715c
static const float k_gridEpsilon = 0.001f;

// Swaps two floats through their bit patterns (the original's xor swap on the integer registers).
inline void FUN_inline_SwapBits(float& p_a, float& p_b)
{
	*(int*) &p_a ^= *(int*) &p_b;
	*(int*) &p_b ^= *(int*) &p_a;
	*(int*) &p_a ^= *(int*) &p_b;
}

// Absolute value by masking the sign bit in place (model.h's FUN_inline_Abs shape).
inline float FUN_inline_GridAbs(float p_value)
{
	unsigned int bits = *(unsigned int*) &p_value & 0x7fffffff;
	return *(float*) &bits;
}

// Sweeps the segment p_start + t * p_dir, t in [0, *p_t], against the triangle p_v0 p_v1 p_v2. On a hit
// the face normal goes to p_normal, the start to p_hit, which is advanced to the hit point, and *p_t
// becomes the fraction of the original length at which it was hit.
// FUNCTION: LEGORACERS2 0x4f8470
int __cdecl RayTriangleIntersect(float* p_start, float* p_dir, float* p_v0, float* p_v1, float* p_v2, float* p_t,
	float* p_normal, float* p_hit)
{
	// The two edges: vector copies with an in-place subtract. The third edge reuses edge[1] and the last axis
	// is written into edge[0]: the original's frame holds just these two vectors, edge[0] below edge[1].
	Vector edge[2];
	edge[0] = *(Vector*) p_v1;
	edge[0] -= *(Vector*) p_v0;
	edge[1] = *(Vector*) p_v2;
	edge[1] -= *(Vector*) p_v1;

	float nz = edge[0].m_x * edge[1].m_y;
	nz -= edge[1].m_x * edge[0].m_y;
	p_normal[2] = nz;
	float nx = edge[1].m_z * edge[0].m_y - edge[0].m_z * edge[1].m_y;
	p_normal[0] = nx;
	float ny = edge[0].m_z * edge[1].m_x - edge[1].m_z * edge[0].m_x;
	p_normal[1] = ny;

	float lo = (ny * p_start[1] + nx * p_start[0]) + nz * p_start[2];
	float hi = ((nx * p_dir[0] + nz * p_dir[2]) + ny * p_dir[1]) * *p_t + lo;
	float plane = (nx * p_v0[0] + ny * p_v0[1]) + nz * p_v0[2];
	if (lo > hi) {
		FUN_inline_SwapBits(lo, hi);
	}

	if (plane >= lo && plane <= hi) {
		float cz = edge[0].m_y * p_dir[0] - edge[0].m_x * p_dir[1];
		float cx = edge[0].m_z * p_dir[1] - edge[0].m_y * p_dir[2];
		float cy = edge[0].m_x * p_dir[2] - edge[0].m_z * p_dir[0];
		float sy = cy * p_start[1];
		float s = (cz * p_start[2] + sy) + cx * p_start[0];
		lo = (cx * p_v0[0] + cy * p_v0[1]) + cz * p_v0[2];
		hi = (cx * p_v2[0] + cy * p_v2[1]) + cz * p_v2[2];
		if (lo > hi) {
			FUN_inline_SwapBits(lo, hi);
		}

		if (s >= lo && s <= hi) {
			cz = edge[1].m_y * p_dir[0] - edge[1].m_x * p_dir[1];
			cx = edge[1].m_z * p_dir[1] - edge[1].m_y * p_dir[2];
			cy = edge[1].m_x * p_dir[2] - edge[1].m_z * p_dir[0];
			sy = cy * p_start[1];
			s = (cz * p_start[2] + sy) + cx * p_start[0];
			lo = (cx * p_v1[0] + cy * p_v1[1]) + cz * p_v1[2];
			hi = (cx * p_v0[0] + cy * p_v0[1]) + cz * p_v0[2];
			if (lo > hi) {
				FUN_inline_SwapBits(lo, hi);
			}

			if (s >= lo && s <= hi) {
				edge[1] = *(Vector*) p_v0;
				edge[1] -= *(Vector*) p_v2;
				edge[0].m_z = edge[1].m_y * p_dir[0] - edge[1].m_x * p_dir[1];
				edge[0].m_x = edge[1].m_z * p_dir[1] - edge[1].m_y * p_dir[2];
				edge[0].m_y = edge[1].m_x * p_dir[2] - edge[1].m_z * p_dir[0];
				s = (edge[0].m_y * p_start[1] + edge[0].m_z * p_start[2]) + edge[0].m_x * p_start[0];
				lo = ((Vector*) p_v2)->FUN_00431ef0(edge[0]);
				hi = ((Vector*) p_v1)->FUN_00431ef0(edge[0]);
				if (lo > hi) {
					FUN_inline_SwapBits(lo, hi);
				}

				if (s >= lo && s <= hi) {
					float num = plane - ((Vector*) p_start)->FUN_00431ef0(*(Vector*) p_normal);
					float den = ((Vector*) p_dir)->FUN_00431ef0(*(Vector*) p_normal);
					if (FUN_inline_GridAbs(den) >= 0.00001f) {
						float f = num / den;
						*(Vector*) p_hit = *(Vector*) p_start;
						((sGridVec3*) p_hit)->FUN_004f88c0(f, (sGridVec3*) p_dir);
						*p_t = f / *p_t;
						return 1;
					}
				}
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f88c0
sGridVec3& sGridVec3::FUN_004f88c0(float p_scale, const sGridVec3* p_other)
{
	m_x += p_scale * p_other->m_x;
	m_y += p_scale * p_other->m_y;
	m_z += p_scale * p_other->m_z;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4f88f0
int Rasterise(float p_x, float p_y, float p_dx, float p_dy, int p_w, int p_h, tGridCellCallback p_callback)
{
	if (FUN_004f8ab0(&p_x, &p_y, &p_dx, &p_dy, (float) p_w, (float) p_h)) {
		float cellX = (float) FUN_inline_FloatToInt(p_x - 0.5f) + 0.5f;
		float cellY = (float) FUN_inline_FloatToInt(p_y - 0.5f) + 0.5f;
		while (1) {
			int x = FUN_inline_FloatToInt(cellX - 0.5f);
			int y = FUN_inline_FloatToInt(cellY - 0.5f);
			if (!p_callback(x, y)) {
				break;
			}

			float ty = 1000.0f;
			float tx = 1000.0f;
			float stepX = 0.0f;
			float stepY = 0.0f;
			float edge;
			if (p_dx < -k_gridEpsilon) {
				stepX = -0.5f;
				edge = cellX + stepX;
				tx = (edge - p_x) / p_dx;
			}
			else if (p_dx > k_gridEpsilon) {
				stepX = 0.5f;
				edge = cellX + stepX;
				tx = (edge - p_x) / p_dx;
			}

			if (p_dy < -k_gridEpsilon) {
				stepY = -0.5f;
				edge = cellY + stepY;
				ty = (edge - p_y) / p_dy;
			}
			else if (p_dy > k_gridEpsilon) {
				stepY = 0.5f;
				edge = cellY + stepY;
				ty = (edge - p_y) / p_dy;
			}

			if (ty < tx) {
				if (ty > 1.0f) {
					return 1;
				}

				cellY = stepY + stepY + cellY;
			}
			else {
				if (tx > 1.0f) {
					return 1;
				}

				cellX = stepX + stepX + cellX;
			}
		}
	}

	return 1;
}

inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x4f8ab0
int FUN_004f8ab0(float* p_x, float* p_y, float* p_dx, float* p_dy, float p_w, float p_h)
{
	float dx = *p_dx;
	if (FUN_inline_AbsBits(dx) > 0.0001f || FUN_inline_AbsBits(*p_dy) > 0.0001f) {
		float min0;
		float max0;
		float min1;
		float max1;
		if (FUN_004f8c40(*p_x, dx, p_w, &min0, &max0) && FUN_004f8c40(*p_y, *p_dy, p_h, &min1, &max1) &&
			min0 <= max1 && !(max0 < min1)) {
			float lo = min0 > min1 ? min0 : min1;
			float hi = max0 < max1 ? max0 : max1;
			*p_x = lo * *p_dx + *p_x;
			*p_y = lo * *p_dy + *p_y;
			*p_dx = (hi - lo) * *p_dx;
			*p_dy = (hi - lo) * *p_dy;
			return 1;
		}

		return 0;
	}

	if (*p_x < 0.0f) {
		return 0;
	}

	if (*p_x <= p_w) {
		if (*p_y < 0.0f) {
			return 0;
		}

		if (*p_y <= p_h) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f8c40
int FUN_004f8c40(float p_pos, float p_dir, float p_size, float* p_min, float* p_max)
{
	float edge = p_size - 0.5f;
	if (p_dir > k_gridEpsilon) {
		if (p_pos <= p_size) {
			float t;
			if (!(p_pos < 0.5f)) {
				t = 0.0f;
			}
			else {
				t = (0.5f - p_pos) / p_dir;
			}

			*p_min = t;
			t = (edge - p_pos) / p_dir;
			*p_max = t;
			if (t > 1.0f) {
				*p_max = 1.0f;
				return 1;
			}

			return 1;
		}
	}
	else {
		if (-k_gridEpsilon > p_dir) {
			if (p_pos < 0.0f) {
				return 0;
			}
			float t = (0.5f - p_pos) / p_dir;
			*p_max = t;
			if (t > 1.0f) {
				*p_max = 1.0f;
			}

			if (p_pos <= edge) {
				t = 0.0f;
			}
			else {
				t = (edge - p_pos) / p_dir;
			}

			*p_min = t;
			return 1;
		}
		if (p_pos < 0.0f) {
			return 0;
		}

		if (p_pos <= p_size) {
			*p_min = 0.0f;
			*p_max = 1.0f;
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f8da0
void FUN_004f8da0(float p_x0, float p_z0, float p_x1, float p_z1, float p_originX, float p_originZ, float p_sizeX,
	float p_sizeZ, int p_cellsX, int p_cellsZ, int (*p_callback)(int, int))
{
	float scaleX = (float) p_cellsX / p_sizeX;
	float scaleZ = (float) p_cellsZ / p_sizeZ;
	Rasterise((p_x0 - p_originX) * scaleX, (p_z0 - p_originZ) * scaleZ, scaleX * p_x1, scaleZ * p_z1, p_cellsX,
		p_cellsZ, p_callback);
}
