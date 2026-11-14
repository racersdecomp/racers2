#include "maths.h"
#include "gridtrace.h"

// Compilation unit 0x4f8450 - 0x4f8e00. 0x4f8450 (jmp thunk) / 0x4f8460: compiler-generated
// dynamic initialiser of this unit's copy of g_twoPi, from maths.h. Not annotated.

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

inline float FUN_inline_Abs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x4f8ab0
int FUN_004f8ab0(float* p_x, float* p_y, float* p_dx, float* p_dy, float p_w, float p_h)
{
	float dx = *p_dx;
	if (FUN_inline_Abs(dx) > 0.0001f || FUN_inline_Abs(*p_dy) > 0.0001f) {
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
