#include "maths.h"
#include "collisionbody.h"

// Compilation unit 0x4f50c0 - 0x4f5120. 0x4f50c0 (jmp thunk) / 0x4f50d0: compiler-generated
// initialiser of this unit's DOUBLE_PI (from maths.h), not annotated.

// FUNCTION: LEGORACERS2 0x4f50e0
cUnk0x4f50e0::cUnk0x4f50e0()
{
	m_pos.m_x = 0.0f;
	m_pos.m_y = 0.0f;
	m_pos.m_z = 0.0f;

	unsigned int j = 0;
	unsigned int i = 0;

	for (unsigned int base = 0; base < 9; base += 3) {
		for (j = 0; j < 3; j++) {
			if (i == j) {
				((float*) &m_rot)[j + base] = 1.0f;
			} else {
				((float*) &m_rot)[j + base] = 0.0f;
			}
		}

		i++;
	}
}
