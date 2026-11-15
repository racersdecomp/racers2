#include "maths.h"
#include "gridtrace.h"

#include "collisiongrid.h"
#include "flare.h"

// Compilation unit 0x4f8450 - 0x4f8e00. 0x4f8450 (jmp thunk) / 0x4f8460: compiler-generated
// dynamic initialiser of this unit's copy of g_twoPi, from maths.h. Not annotated.

// FUNCTION: LEGORACERS2 0x4f88c0
sGridVec3& sGridVec3::FUN_004f88c0(float p_scale, const sGridVec3* p_other)
{
	m_x += p_scale * p_other->m_x;
	m_y += p_scale * p_other->m_y;
	m_z += p_scale * p_other->m_z;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4f88f0
int FUN_004f88f0(float p_x, float p_y, float p_dx, float p_dy, int p_w, int p_h, tGridCellCallback p_callback)
{
	if (FUN_004f8ab0(&p_x, &p_y, &p_dx, &p_dy, (float) p_w, (float) p_h)) {
		float cellX = (float) FUN_inline_FloatToInt(p_x - 0.5f) + 0.5f;
		float cellY = (float) FUN_inline_FloatToInt(p_y - 0.5f) + 0.5f;
		while (p_callback(FUN_inline_FloatToInt(cellX - 0.5f), FUN_inline_FloatToInt(cellY - 0.5f))) {
			float tx = 1000.0f;
			float stepX = 0.0f;
			float stepY = 0.0f;
			float edge;
			if (-0.001f <= p_dx) {
				if (0.001f < p_dx) {
					edge = cellX + 0.5f;
					stepX = 0.5f;
					tx = (edge - p_x) / p_dx;
				}
			}
			else {
				edge = cellX - 0.5f;
				stepX = -0.5f;
				tx = (edge - p_x) / p_dx;
			}

			float ty = 1000.0f;
			if (-0.001f <= p_dy) {
				if (0.001f < p_dy) {
					edge = cellY + 0.5f;
					stepY = 0.5f;
					ty = (edge - p_y) / p_dy;
				}
			}
			else {
				edge = cellY - 0.5f;
				stepY = -0.5f;
				ty = (edge - p_y) / p_dy;
			}

			if (tx <= ty) {
				if (1.0f < tx) {
					return 1;
				}

				cellX = stepX + stepX + cellX;
			}
			else {
				if (1.0f < ty) {
					return 1;
				}

				cellY = stepY + stepY + cellY;
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f8c40
int FUN_004f8c40(float p_pos, float p_dir, float p_size, float* p_min, float* p_max)
{
	float edge = p_size - 0.5f;
	if (p_dir > 0.001f) {
		if (p_pos <= p_size) {
			float t;
			if (p_pos < 0.5f) {
				t = (0.5f - p_pos) / p_dir;
			}
			else {
				t = 0.0f;
			}

			*p_min = t;
			t = (edge - p_pos) / p_dir;
			*p_max = t;
			if (t > 1.0f) {
				*p_max = 1.0f;
			}

			return 1;
		}
	}
	else if (0.0f <= p_pos) {
		if (p_dir < -0.001f) {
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

		if (p_pos <= p_size) {
			*p_min = 0.0f;
			*p_max = 1.0f;
			return 1;
		}
	}

	return 0;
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
			float lo = min0 <= min1 ? min1 : min0;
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

// FUNCTION: LEGORACERS2 0x4f8da0
void FUN_004f8da0(float p_x0, float p_z0, float p_x1, float p_z1, float p_originX, float p_originZ, float p_sizeX,
	float p_sizeZ, int p_cellsX, int p_cellsZ, int (*p_callback)(int, int))
{
	float scaleX = (float) p_cellsX / p_sizeX;
	float scaleZ = (float) p_cellsZ / p_sizeZ;
	FUN_004f88f0((p_x0 - p_originX) * scaleX, (p_z0 - p_originZ) * scaleZ, scaleX * p_x1, scaleZ * p_z1, p_cellsX,
		p_cellsZ, p_callback);
}
