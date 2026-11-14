#include "camera.h"

// Unit 0x4483b0 - 0x44b0d0.

// FUNCTION: LEGORACERS2 0x448750
void sUnk0x448750::FUN_00448750(int p_index, float p_value)
{
	if (p_value < -1.0f) {
		p_value = -1.0f;
	}
	else if (p_value > 1.0f) {
		p_value = 1.0f;
	}
	(&m_dx)[p_index] = (unsigned char) (int) (p_value * 127.0f);
}
