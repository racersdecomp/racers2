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
