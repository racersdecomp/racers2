#include "bezier.h"
#include "maths.h"

#include <math.h>
#include <stdlib.h>

// Unit 0x50d840 - 0x50d98f (0x50d990/0x50d9d0 after it are oggpack_writeinit/clear, already in
// third_party/xiph) sits just before the
// vendored libvorbis code. 0x50d840 (jmp thunk) / 0x50d850 are the compiler-generated dynamic
// initialiser of this unit's copy of DOUBLE_PI (0x6ff024), from maths.h. Not annotated.

// FUNCTION: LEGORACERS2 0x50d860
float Factorial(int p_n)
{
	float f = 1.0f;
	int i;
	for (i = 1; i <= p_n; i++) {
		f = f * (float) i;
	}

	return f;
}

// FUNCTION: LEGORACERS2 0x50d890
void FUN_0050d890(const Vector* p_points, int p_count, float p_t, Vector& p_out)
{
	Vector zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	int degree = p_count - 1;
	p_out = zero;
	for (int i = 0; i < degree + 1; i++) {
		// One reassigned local: its four references make it the first object packed, so it takes
		// p_count's dead slot and i (set after p_out's last read) takes p_out's.
		float coef = Factorial(degree);
		coef /= Factorial(i);
		coef /= Factorial(degree - i);
		// Two statements: the original evaluates pow(p_t, i) first, (coef * A) * B. One expression
		// `coef * A * B` is reordered by c2 to (coef * B) * A (rule FP-A2, res1; fp2 FP-P2).
		float w = coef * (float) pow(p_t, i);
		w = w * (float) pow(1.0f - p_t, degree - i);
		p_out.m_x = w * p_points[i].m_x + p_out.m_x;
		p_out.m_y = w * p_points[i].m_y + p_out.m_y;
		p_out.m_z = w * p_points[i].m_z + p_out.m_z;
	}
}
